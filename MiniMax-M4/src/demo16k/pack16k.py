#!/usr/bin/env python3
"""Minify the 16k shaders and pack them as one self-extracting LZSS stream.

    pack16k.py <out.bin> <shader> [<shader> ...]

The shaders are minified, joined with a 0x01 separator (which cannot occur in
GLSL source) and compressed as a single stream, so that the four programs share
one decoder and one dictionary.  The stream format is identical to the 4k one
(see src/demo4k/pack4k.py):

    byte < 0x80   a literal
    byte >= 0x80  a match; with w = ((b & 0x7f) << 8) | next byte the copy is
                  w & 15 + 3 bytes long and starts w >> 4 + 1 bytes back
    byte == 0     end of stream

The decoder in demo16k.c unpacks into one buffer and then splits it at the
0x01 bytes, so the separator travels through the compressor like any literal.
"""
import os
import re
import sys

MAX_OFF = 2048
MAX_LEN = 18
MIN_LEN = 3
SEP = b"\x01"


def minify(src: str) -> str:
    src = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
    src = re.sub(r"//[^\n]*", "", src)
    out = []
    for line in src.split("\n"):
        line = line.strip()
        if not line:
            continue
        out.append(line + "\n" if line.startswith("#") else line)
    s = "".join(out)
    s = re.sub(r"[ \t]+", " ", s)
    if "- -" in s or "+ +" in s or "- +" in s or "+ -" in s:
        raise SystemExit("pack16k: minifier would merge two operators into ++/--")
    s = re.sub(r" *([{}()\[\];,=<>+\-*/%&|^!?:]) *", r"\1", s)
    s = re.sub(r" *([{}()\[\];,=<>+\-*/%&|^!?:]) *", r"\1", s)
    return s.strip()


def longest_matches(data: bytes):
    """For every offset, the longest match that ends before the end of data."""
    n = len(data)
    index = {}
    best = [(0, 0)] * n
    for i in range(n):
        lim = min(MAX_LEN, n - i)
        if lim < MIN_LEN:
            continue
        key = data[i:i + MIN_LEN]
        bl, bo = 0, 0
        for j in index.get(key, ()):
            off = i - j
            if off > MAX_OFF:
                continue
            l = MIN_LEN
            while l < lim and data[j + l] == data[i + l]:
                l += 1
            if l > bl:
                bl, bo = l, off
        best[i] = (bl, bo)
        index.setdefault(key, []).append(i)
    return best


def lzss(data: bytes) -> bytes:
    n = len(data)
    best = longest_matches(data)
    INF = 1 << 30
    cost = [INF] * (n + 1)
    step = [None] * (n + 1)
    cost[0] = 0
    for i in range(n):
        c = cost[i]
        if c + 1 < cost[i + 1]:
            cost[i + 1] = c + 1
            step[i + 1] = (1, 0)
        bl, bo = best[i]
        for l in range(MIN_LEN, bl + 1):
            if c + 2 < cost[i + l]:
                cost[i + l] = c + 2
                step[i + l] = (l, bo)
    tokens = []
    i = n
    while i:
        l, o = step[i]
        if l == 1:
            tokens.append(data[i - 1])
        else:
            w = ((o - 1) << 4) | (l - MIN_LEN)
            tokens.append(w & 0xFF)
            tokens.append(0x80 | (w >> 8))
        i -= l
    tokens.reverse()
    return bytes(tokens)


def unpack(stream: bytes) -> bytes:
    """Reference decoder -- must mirror demo16k_init() exactly."""
    out = bytearray()
    s = iter(stream)
    for b in s:
        if b == 0:
            break
        if b & 0x80:
            w = ((b & 0x7F) << 8) | next(s)
            l, o = (w & 15) + 3, (w >> 4) + 1
            for _ in range(l):
                out.append(out[-o])
        else:
            out.append(b)
    return bytes(out)


def main() -> int:
    if len(sys.argv) < 3:
        print(__doc__, file=sys.stderr)
        return 2
    parts = []
    for path in sys.argv[2:]:
        src = open(path).read()
        parts.append(minify(src).encode())
    plain = SEP.join(parts)
    if any(c == 0 or c >= 0x80 for c in plain):
        raise SystemExit("pack16k: the shaders must be plain ASCII")
    packed = lzss(plain) + b"\0"
    if len(packed) >= len(plain) + 1:
        packed = plain + b"\0"
    if unpack(packed) != plain:
        raise SystemExit("pack16k: round trip check failed")
    open(sys.argv[1], "wb").write(packed)
    print("pack16k: %d bytes of GLSL in %d shaders -> %d minified -> %d packed" %
          (sum(len(open(p).read()) for p in sys.argv[2:]), len(parts),
           len(plain), len(packed)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
