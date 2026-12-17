#!/usr/bin/env python3
"""tools/elfrpath.py -- remove DT_RPATH / DT_RUNPATH from an ELF, in place.

    elfrpath.py <elf>

The nix gcc wrapper links every binary with a runpath that points into the
store.  ENVIRONMENT.json documents the intended shape of a native executable
here -- the /lib64/ld-linux-x86-64.so.2 loader and libraries resolved by
soname -- and the runpath is not needed for that.  Dropping the entry rewrites
.dynamic in place, so the file size, and with it the exact size requirement,
is untouched.  (patchelf does the same job but repacks the file and grows it
by a few kilobytes.)
"""
import struct
import sys

DT_NULL, DT_RPATH, DT_RUNPATH = 0, 15, 29
PT_DYNAMIC = 2
SHT_DYNAMIC = 6


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__, file=sys.stderr)
        return 2
    path = sys.argv[1]
    d = bytearray(open(path, "rb").read())
    e_phoff, = struct.unpack_from("<Q", d, 32)
    e_shoff, = struct.unpack_from("<Q", d, 40)
    e_phentsize, e_phnum = struct.unpack_from("<HH", d, 54)
    e_shentsize, e_shnum = struct.unpack_from("<HH", d, 58)

    dyn = None
    for i in range(e_phnum):
        p = struct.unpack_from("<IIQQQQQQ", d, e_phoff + i * e_phentsize)
        if p[0] == PT_DYNAMIC:
            dyn = p
            break
    if dyn is None:
        print("elfrpath: no PT_DYNAMIC, nothing to do")
        return 0

    off, size = dyn[2], dyn[5]
    entries = [struct.unpack_from("<qQ", d, o) for o in range(off, off + size, 16)]
    keep = [e for e in entries if e[0] not in (DT_RPATH, DT_RUNPATH)]
    if len(keep) == len(entries):
        print("elfrpath: no runpath present")
        return 0
    keep = [e for e in keep if e[0] != DT_NULL] + [(DT_NULL, 0)]
    for i, (tag, val) in enumerate(keep):
        struct.pack_into("<qQ", d, off + i * 16, tag, val)
    for i in range(len(keep), len(entries)):          # leave no stale tail
        struct.pack_into("<qQ", d, off + i * 16, DT_NULL, 0)

    if e_shoff and e_shnum:                           # keep readelf honest
        for i in range(e_shnum):
            o = e_shoff + i * e_shentsize
            sh = struct.unpack_from("<IIQQQQIIQQ", d, o)
            if sh[1] == SHT_DYNAMIC and sh[4] == off:
                struct.pack_into("<Q", d, o + 32, len(keep) * 16)
                break

    with open(path, "wb") as f:
        f.write(d)
    print("elfrpath: removed %d runpath entr%s, %d bytes"
          % (len(entries) - len(keep), "y" if len(entries) - len(keep) == 1 else "ies",
             len(d)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
