#!/usr/bin/env python3
"""Extract the loadable payload of the inner 4k ELF, LZMA-compress it with the
x86 BCJ filter, and emit a C header for the self-decompression stub."""
import lzma, struct, sys

def main(inner_path, out_header):
    d = open(inner_path, 'rb').read()
    assert d[:4] == b'\x7fELF'
    phoff = struct.unpack_from('<Q', d, 32)[0]
    phentsize = struct.unpack_from('<H', d, 54)[0]
    phnum = struct.unpack_from('<H', d, 56)[0]
    end = 0
    for i in range(phnum):
        o = phoff + i * phentsize
        ptype = struct.unpack_from('<I', d, o)[0]
        p_offset, _, _, p_filesz, _ = struct.unpack_from('<QQQQQ', d, o + 8)
        if ptype in (1, 2, 3, 4, 6, 7):
            end = max(end, p_offset + p_filesz)
    payload = d[:end]
    filters = [
        {'id': lzma.FILTER_X86},
        {'id': lzma.FILTER_LZMA2, 'preset': 9 | lzma.PRESET_EXTREME,
         'lc': 0, 'lp': 0, 'pb': 0},
    ]
    comp = lzma.compress(payload, format=lzma.FORMAT_XZ, filters=filters)
    with open(out_header, 'w') as f:
        f.write('#define PAYLEN %d\n' % len(comp))
        f.write('static const unsigned char PAY[%d] = {\n' % len(comp))
        for i in range(0, len(comp), 32):
            f.write(','.join(str(b) for b in comp[i:i+32]) + ',\n')
        f.write('};\n')
    print(f'inner payload {len(payload)} bytes -> compressed {len(comp)} bytes')

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
