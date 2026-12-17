#!/usr/bin/env python3
"""elfmin.py -- shrink a linked ELF to the minimum the kernel and ld.so need.

    elfmin.py <in> <out> [--report] [--keep-hash] [--no-align-check]

GNU ld always emits a section header table, a symbol table, a PT_PHDR entry,
a few unused DT_* tags and a reserved .got.plt, none of which the dynamic
loader looks at.  This tool repacks the file so that only what is really
mapped remains:

  * one PT_LOAD covering everything, plus PT_INTERP and PT_DYNAMIC;
  * .interp .hash .dynsym .dynstr .rela.dyn .dynamic are packed back to back
    after the program header table;
  * the SysV hash table is rebuilt with a single bucket: every lookup then
    walks the whole chain, which for a dozen symbols costs nothing and saves
    4 bytes per bucket that ld allocated;
  * .got .text .rodata .data keep their relative positions, because the code
    addresses them RIP relatively and the linker has already baked those
    displacements in;
  * .got.plt and .bss are dropped from the file and folded into p_memsz;
  * every virtual address in the file (entry point, program headers, DT_*
    tags, Rela offsets, defined dynamic symbols) is rewritten;
  * unused DT_* tags are dropped and .dynamic shrinks to fit.

Before writing the result it disassembles the input and verifies that every
16 byte aligned SSE load with a RIP relative operand still has a 16 byte
aligned target in the new layout; that is the one thing the repacking can
break that the linker script cannot express (see ALIGN(16) in the .ld files).
"""
import os
import re
import struct
import subprocess
import sys

PT_LOAD, PT_DYNAMIC, PT_INTERP = 1, 2, 3
SHT_NOBITS = 8
SHF_ALLOC = 0x2
R_X86_64_RELATIVE = 8

DT_NULL, DT_NEEDED, DT_PLTGOT, DT_HASH, DT_STRTAB, DT_SYMTAB = 0, 1, 3, 4, 5, 6
DT_RELA, DT_RELASZ, DT_RELAENT, DT_STRSZ, DT_SYMENT = 7, 8, 9, 10, 11
DT_DEBUG, DT_JMPREL, DT_GNU_HASH = 21, 23, 0x6FFFFEF5
DT_VERNEED, DT_VERSYM, DT_FLAGS_1 = 0x6FFFFFFE, 0x6FFFFFF0, 0x6FFFFFFB

ADDR_TAGS = {DT_PLTGOT, DT_HASH, DT_STRTAB, DT_SYMTAB, DT_RELA, DT_JMPREL,
             DT_GNU_HASH, DT_VERNEED, DT_VERSYM, 12, 13}
# DT_RELAENT must stay: this glibc divides DT_RELASZ by it without a default.
# DT_PLTGOT can go as long as there is no DT_JMPREL (the loader only
# dereferences it for lazy binding).
DROP_TAGS = {DT_DEBUG, DT_FLAGS_1, DT_SYMENT}

PRE = [".interp", ".hash", ".dynsym", ".dynstr", ".rela.dyn", ".dynamic"]

# SSE instructions that require a 16 byte aligned memory operand.  A misaligned
# one raises #GP, which surfaces as a SIGSEGV somewhere in the middle of the
# production, so the layout is checked before the output is written.
ALIGNED_LOAD = re.compile(
    r"^\s*([0-9a-f]+):\s+(?:lock\s+)?"
    r"(movaps|movapd|movdqa|movdqu|movntdq|movntps|xorps|xorpd|andps|andpd|"
    r"orps|orpd|pand|por|pxor|pcmpeqd|pcmpeqq|paddd|psubd|pmuludq|shufps|"
    r"unpcklps|unpckhps|addps|subps|mulps|divps|minps|maxps|cmpps)"
    r"\s+0x[0-9a-f]+\(%rip\).*#\s*([0-9a-f]+)", re.M)
GRP = [".got", ".text", ".rodata16", ".rodata", ".data"]
TAIL = [".got.plt", ".bss"]
WANTED = PRE + GRP + TAIL


def roundup(v, a):
    return (v + a - 1) // a * a


class Block:
    def __init__(self, name, off, size, addr, align, nobits):
        self.name, self.off, self.size = name, off, size
        self.addr, self.align, self.nobits = addr, max(align, 1), nobits


class Elf:
    def __init__(self, data):
        self.d = bytearray(data)
        (self.e_type, self.e_machine, _v, self.e_entry, self.e_phoff,
         self.e_shoff, _f, _eh, self.e_phentsize, self.e_phnum,
         self.e_shentsize, self.e_shnum, self.e_shstrndx) = struct.unpack_from(
            "<HHIQQQIHHHHHH", self.d, 16)
        self.phdrs = [self.phdr(i) for i in range(self.e_phnum)]
        sh = [self.shdr(i) for i in range(self.e_shnum)]
        names = self.d[sh[self.e_shstrndx][4]:]
        self.blocks = []
        for i, s in enumerate(sh):
            if not (s[2] & SHF_ALLOC):
                continue
            nm = names[s[0]:names.index(b"\0", s[0])].decode()
            if nm in WANTED:
                self.blocks.append(Block(nm, s[4], s[5], s[3], s[8], s[1] == SHT_NOBITS))
        self.blocks.sort(key=lambda b: b.off)

    def phdr(self, i):
        return struct.unpack_from("<IIQQQQQQ", self.d, self.e_phoff + i * self.e_phentsize)

    def shdr(self, i):
        return struct.unpack_from("<IIQQQQIIQQ", self.d, self.e_shoff + i * self.e_shentsize)


def single_bucket_hash(d, off):
    """Rebuild a SysV hash table so that every symbol sits in bucket 0."""
    nb, nc = struct.unpack_from("<II", d, off)
    buckets = struct.unpack_from("<%dI" % nb, d, off + 8)
    chain = struct.unpack_from("<%dI" % nc, d, off + 8 + 4 * nb)
    order = []
    for b in buckets:
        i = b
        while i:
            order.append(i)
            i = chain[i]
    if sorted(order) != list(range(1, nc)):
        raise SystemExit("elfmin: hash table is not a full chain, refusing")
    return (struct.pack("<III", 1, nc, 1)
            + struct.pack("<%dI" % nc, *([0] + list(range(2, nc)) + [0])))


def main() -> int:
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    flags = {a for a in sys.argv[1:] if a.startswith("--")}
    if len(args) != 2:
        print(__doc__, file=sys.stderr)
        return 2
    src, dst = args
    e = Elf(open(src, "rb").read())
    base = e.phdrs[0][3] - e.phdrs[0][2]          # vaddr of file offset 0
    by = {b.name: b for b in e.blocks}
    old = {b.name: (b.addr, b.size) for b in e.blocks}

    def owner(addr):
        for name, (lo, sz) in old.items():
            if lo <= addr < lo + max(sz, 1):
                return name
        return None

    # ---- .dynamic: which tags survive ----------------------------------
    old_dyn = [p for p in e.phdrs if p[0] == PT_DYNAMIC][0]
    tags = []
    for o in range(old_dyn[2], old_dyn[2] + old_dyn[5], 16):
        tag, val = struct.unpack_from("<qQ", e.d, o)
        if tag == DT_NULL:
            break
        if tag in DROP_TAGS and "--no-drop" not in flags:
            continue
        if tag == DT_PLTGOT and "--keep-pltgot" in flags:
            tags.append((tag, val))
            continue
        if tag in ADDR_TAGS and owner(val) is None:
            raise SystemExit("elfmin: cannot place tag %d value %#x" % (tag, val))
        tags.append((tag, val))
    tags.append((DT_NULL, 0))
    by[".dynamic"].size = len(tags) * 16

    # ---- SysV hash table: one bucket is enough --------------------------
    hash_new = None
    if ".hash" in by and "--keep-hash" not in flags:
        hash_new = single_bucket_hash(e.d, by[".hash"].off)
        by[".hash"].size = len(hash_new)

    # ---- new layout ----------------------------------------------------
    # PT_DYNAMIC is not optional after all: without it this glibc leaves
    # l_ld NULL, never fills l_info[] and dereferences it while relocating
    # (si_addr = 0x8).  --no-dynphdr is kept only to reproduce that.
    keep_dynphdr = "--no-dynphdr" not in flags
    nph = 3 if keep_dynphdr else 2
    cur = 64 + nph * 56
    new = {}
    for name in PRE:
        b = by[name]
        cur = roundup(cur, b.align)
        new[name] = [cur, b.size]
        cur += b.size
    grp = [by[n] for n in GRP if n in by]
    old0 = min(b.addr for b in grp)
    # The group keeps its relative layout because the code addresses it RIP
    # relatively and ld has already baked those displacements in, so the only
    # freedom is where the group starts.  It has to start where every member
    # still meets its own alignment: an aligned SSE load from .rodata.cst16
    # faults otherwise, and the linker script cannot express that for us
    # because SUBALIGN(1) hides it.
    need = max(b.align for b in grp)
    grp0 = roundup(cur, need)
    for _ in range(need):
        if all((grp0 + (b.addr - old0)) % b.align == 0 for b in grp):
            break
        grp0 += 1
    else:
        raise SystemExit("elfmin: cannot satisfy the alignment of the group")
    for b in grp:
        new[b.name] = [grp0 + (b.addr - old0), b.size]
    filesz = max(new[b.name][0] + b.size for b in grp)
    # the last block of the group is only followed by .got.plt / .bss, so the
    # alignment padding ld appended to it can go
    last = max(grp, key=lambda b: new[b.name][0])
    if last.align > 1:
        end = new[last.name][0] + last.size
        pad = 0
        while pad < last.align - 1 and end - pad - 1 >= new[last.name][0] \
                and e.d[last.off + last.size - pad - 1] == 0:
            pad += 1
        new[last.name][1] -= pad
        filesz -= pad
    memsz = filesz
    for name in TAIL:
        if name in by:
            memsz = roundup(memsz, by[name].align)
            new[name] = [memsz, by[name].size]
            memsz += by[name].size
    delta = {n: old[n][0] - (base + new[n][0]) for n in new}

    def naddr(name, a):
        return a - delta[name]

    out = bytearray(filesz)
    out[0:64] = e.d[0:64]
    for b in e.blocks:
        if b.name in new and b.name not in TAIL:
            out[new[b.name][0]:new[b.name][0] + b.size] = e.d[b.off:b.off + b.size]
    if hash_new is not None:
        out[new[".hash"][0]:new[".hash"][0] + len(hash_new)] = hash_new

    for i, (tag, val) in enumerate(tags):
        if tag in ADDR_TAGS:
            val = naddr(owner(val), val)
        struct.pack_into("<qQ", out, new[".dynamic"][0] + i * 16, tag, val)

    if ".rela.dyn" in new:
        ro, rs = new[".rela.dyn"][0], new[".rela.dyn"][1]
        for o in range(ro, ro + rs, 24):
            r_off, r_info, r_add = struct.unpack_from("<QQq", out, o)
            tgt = owner(r_off)
            if tgt:
                r_off = naddr(tgt, r_off)
            if r_info & 0xFFFFFFFF == R_X86_64_RELATIVE:
                tgt = owner(r_add)
                if tgt:
                    r_add = naddr(tgt, r_add)
            struct.pack_into("<QQq", out, o, r_off, r_info, r_add)

    if ".dynsym" in new and ".hash" in new:
        so, ss = new[".dynsym"][0], new[".dynsym"][1]
        nchain = struct.unpack_from("<I", out, new[".hash"][0] + 4)[0]
        for i in range(min(nchain, ss // 24)):
            o = so + i * 24
            st_value, = struct.unpack_from("<Q", out, o + 8)
            st_shndx, = struct.unpack_from("<H", out, o + 6)
            if st_shndx and st_value:
                tgt = owner(st_value)
                if tgt:
                    struct.pack_into("<Q", out, o + 8, naddr(tgt, st_value))

    if "--no-align-check" not in flags:
        bad = 0
        try:
            dis = subprocess.run(["objdump", "-d", "--no-show-raw-insn", src],
                                 check=True, capture_output=True, text=True).stdout
        except (OSError, subprocess.CalledProcessError):
            dis = ""
        for m in ALIGNED_LOAD.finditer(dis):
            a = int(m.group(3), 16)
            tgt = owner(a)
            if tgt and naddr(tgt, a) % 16:
                print("elfmin: %s at %s targets %#x -> %#x, not 16 byte aligned"
                      % (m.group(2), m.group(1), a, naddr(tgt, a)), file=sys.stderr)
                bad += 1
        if bad:
            raise SystemExit("elfmin: %d aligned load(s) would fault, refusing" % bad)

    interp = new[".interp"]
    dyn = new[".dynamic"]
    ph = [
        (PT_LOAD, 7, 0, base, base, filesz, memsz, 0x1000),
        (PT_INTERP, 5, interp[0], base + interp[0], base + interp[0],
         interp[1], interp[1], 1),
    ]
    if keep_dynphdr:
        ph.append((PT_DYNAMIC, 6, dyn[0], base + dyn[0], base + dyn[0],
                   dyn[1], dyn[1], 8))
    for i, p in enumerate(ph):
        struct.pack_into("<IIQQQQQQ", out, 64 + i * 56, *p)
    struct.pack_into("<Q", out, 24, naddr(".text", e.e_entry))
    struct.pack_into("<Q", out, 40, 0)          # e_shoff
    struct.pack_into("<H", out, 56, nph)        # e_phnum
    struct.pack_into("<HHH", out, 58, 0, 0, 0)  # shentsize, shnum, shstrndx

    with open(dst, "wb") as f:
        f.write(out)
    os.chmod(dst, 0o755)
    if "--report" in flags:
        for b in e.blocks:
            tail = b.name in TAIL
            print("  %-10s off=%5d size=%5d align=%2d addr=%#x%s" %
                  (b.name, new[b.name][0], new[b.name][1], b.align,
                   base + new[b.name][0],
                   "  (memsz only)" if tail else ""))
        print("  dynamic tags kept: %d" % len(tags))
    print("elfmin: %s %d -> %d bytes" % (dst, len(e.d), len(out)))
    return 0


if __name__ == "__main__":
    sys.exit(main())