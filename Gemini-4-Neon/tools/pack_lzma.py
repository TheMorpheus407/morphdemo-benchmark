#!/usr/bin/env python3
"""Pack a native x86-64 ELF into a self-extracting LZMA1 ELF of exact byte size."""
import lzma
import os
import struct
import sys


VADDR = 0x400000
EHDR_SIZE = 64
PHDR_SIZE = 56
HDR_SIZE = EHDR_SIZE + PHDR_SIZE


def strip_elf_section_headers(data: bytes) -> bytes:
    """Remove unused ELF64 section header table (Linux loader only reads program headers)."""
    if len(data) < 64 or data[:4] != b"\x7fELF" or data[4] != 2:
        return data
    e_phoff = struct.unpack_from("<Q", data, 32)[0]
    e_phentsize, e_phnum = struct.unpack_from("<HH", data, 54)
    max_end = e_phoff + e_phentsize * e_phnum
    for i in range(e_phnum):
        off = e_phoff + i * e_phentsize
        p_offset, p_vaddr, p_paddr, p_filesz = struct.unpack_from("<QQQQ", data, off + 8)
        if p_offset + p_filesz > max_end:
            max_end = p_offset + p_filesz
    buf = bytearray(data[:max_end])
    struct.pack_into("<Q", buf, 40, 0)       # e_shoff = 0
    struct.pack_into("<HHH", buf, 58, 0, 0, 0)  # e_shentsize, e_shnum, e_shstrndx = 0
    return bytes(buf)


def make_elf_header(target_size: int) -> bytes:
    entry = VADDR + HDR_SIZE
    e_ident = (
        b"\x7fELF"
        + bytes([2, 1, 1, 0])  # ELFCLASS64, ELFDATA2LSB, EV_CURRENT, ELFOSABI_NONE
        + b"\x00" * 8
    )
    ehdr = struct.pack(
        "<16sHHIQQQIHHHHHH",
        e_ident,
        2,          # ET_EXEC
        62,         # EM_X86_64
        1,          # EV_CURRENT
        entry,      # e_entry
        EHDR_SIZE,  # e_phoff
        0,          # e_shoff
        0,          # e_flags
        EHDR_SIZE,  # e_ehsize
        PHDR_SIZE,  # e_phentsize
        1,          # e_phnum
        0,          # e_shentsize
        0,          # e_shnum
        0,          # e_shstrndx
    )
    phdr = struct.pack(
        "<IIQQQQQQ",
        1,            # PT_LOAD
        5,            # PF_R | PF_X
        0,            # p_offset
        VADDR,        # p_vaddr
        VADDR,        # p_paddr
        target_size,  # p_filesz
        target_size,  # p_memsz
        0x1000,       # p_align
    )
    assert len(ehdr) == EHDR_SIZE and len(phdr) == PHDR_SIZE
    return ehdr + phdr


def best_lzma1(data: bytes, force_lc0: bool = False) -> tuple[bytes, int]:
    best = None
    dict_size = max(1 << 16, min(1 << 22, 1 << (len(data).bit_length() + 1)))
    lcs = (0,) if force_lc0 else (3, 2, 1, 0)
    configs = [(nl, mf) for nl in (273, 128, 64, 32) for mf in (lzma.MF_BT4, lzma.MF_BT3)] if force_lc0 else [(273, lzma.MF_BT4)]
    for lc in lcs:
        for nl, mf in configs:
            filters = [
                {
                    "id": lzma.FILTER_LZMA1,
                    "dict_size": dict_size,
                    "lc": lc,
                    "lp": 0,
                    "pb": 0,
                    "mode": lzma.MODE_NORMAL,
                    "nice_len": nl,
                    "mf": mf,
                    "depth": 0,
                }
            ]
            comp = lzma.compress(data, format=lzma.FORMAT_RAW, filters=filters)
            if best is None or len(comp) < len(best[0]):
                best = (comp, lc)
    assert best is not None
    return best


def main() -> int:
    args = sys.argv[1:]
    force_lc0 = False
    if args and args[0] == "--lc0":
        force_lc0 = True
        args = args[1:]
    if len(args) != 4:
        print(f"Usage: {sys.argv[0]} [--lc0] <stub.bin> <inner_elf> <output_elf> <exact_size>", file=sys.stderr)
        return 2

    stub_path, inner_path, out_path, target_s = args
    target_size = int(target_s)

    with open(stub_path, "rb") as f:
        stub = f.read()
    with open(inner_path, "rb") as f:
        raw_payload = f.read()

    payload = strip_elf_section_headers(raw_payload)
    comp, lc = best_lzma1(payload, force_lc0=force_lc0)
    meta = struct.pack("<I", len(payload)) if force_lc0 else struct.pack("<IB", len(payload), lc)
    hdr = make_elf_header(target_size)
    image = hdr + stub + meta + comp
    used = len(image)
    slack = target_size - used

    print(
        f"[pack_lzma] {os.path.basename(out_path)}: "
        f"raw={len(raw_payload)}B (sstripped={len(payload)}B) "
        f"-> lzma(lc={lc},pb=0)={len(comp)}B "
        f"+ hdr({len(hdr)}B) + stub({len(stub)}B) + meta({len(meta)}B) "
        f"= {used}B / {target_size}B (slack={slack}B)"
    )

    if slack < 0:
        print(f"ERROR: Exceeds target size by {-slack} bytes!", file=sys.stderr)
        return 1

    final_bytes = image + b"\x00" * slack
    assert len(final_bytes) == target_size

    with open(out_path, "wb") as f:
        f.write(final_bytes)
    os.chmod(out_path, 0o755)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
