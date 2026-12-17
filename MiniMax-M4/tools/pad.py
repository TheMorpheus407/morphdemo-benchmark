#!/usr/bin/env python3
"""Pad (or fail on) a raw executable so that it has an exact size on disk.

The padding is appended as a plain, non-loadable data blob after the last
section of the ELF file, so the executable stays a valid ELF binary and the
loader never maps the extra bytes.

    pad.py <input> <output> <exact_size>
"""
import sys
import os


def main() -> int:
    if len(sys.argv) != 4:
        print(__doc__, file=sys.stderr)
        return 2
    src, dst, want = sys.argv[1], sys.argv[2], int(sys.argv[3])
    data = open(src, "rb").read()
    if len(data) > want:
        print(f"pad.py: {src} is {len(data)} bytes, larger than the required {want}",
              file=sys.stderr)
        return 1
    pad = want - len(data)
    blob = b"\nMORPHDEMO-PAD\n" * (pad // 15) + b"\n" * (pad % 15)
    blob = blob[:pad]
    with open(dst, "wb") as f:
        f.write(data)
        f.write(blob)
    os.chmod(dst, 0o755)
    print(f"pad.py: {dst} {len(data)} + {pad} = {os.path.getsize(dst)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
