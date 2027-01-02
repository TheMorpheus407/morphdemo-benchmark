#!/usr/bin/env python3
"""Strip section headers, truncate non-loaded bytes, pad to exact target size."""
import struct, sys, os

def main(src, dst, target):
    target = int(target)
    d = bytearray(open(src, 'rb').read())
    assert d[:4] == b'\x7fELF' and d[4] == 2 and d[5] == 1
    e_phoff = struct.unpack_from('<Q', d, 32)[0]
    e_phentsize = struct.unpack_from('<H', d, 54)[0]
    e_phnum = struct.unpack_from('<H', d, 56)[0]
    end = 0
    for i in range(e_phnum):
        o = e_phoff + i * e_phentsize
        p_type = struct.unpack_from('<I', d, o)[0]
        p_offset, p_vaddr, p_paddr, p_filesz, p_memsz = struct.unpack_from('<QQQQQ', d, o + 8)
        if p_type == 1:  # PT_LOAD
            end = max(end, p_offset + p_filesz)
        elif p_type in (2, 3, 4, 6, 7):  # DYNAMIC, INTERP, NOTE, PHDR
            end = max(end, p_offset + p_filesz)
    if end == 0:
        raise SystemExit('no PT_LOAD')
    # Clear section header table fields in ELF64 header.
    struct.pack_into('<Q', d, 40, 0)          # e_shoff
    struct.pack_into('<HHH', d, 58, 0, 0, 0)  # e_shentsize, e_shnum, e_shstrndx
    if end > target:
        raise SystemExit(f'ELF payload {end} bytes exceeds target {target}')
    out = bytes(d[:end]) + b'\x00' * (target - end)
    with open(dst, 'wb') as f:
        f.write(out)
    os.chmod(dst, 0o755)
    print(f'{dst}: payload={end} bytes, final={os.path.getsize(dst)} bytes')

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2], sys.argv[3])
