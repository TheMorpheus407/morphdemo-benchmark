#!/usr/bin/env python3
"""Minify the 4k shader and pack it as a self-extracting LZSS stream.

    pack4k.py <shader.frag> <out.bin>

The minifier only removes comments and redundant white space; the shader
source is written in a compact style already (short identifiers, no
unnecessary parentheses).  The #version line is kept on a line of its own.

The compressed stream is byte oriented so that the decoder in demo4k.c stays
tiny:

    byte < 0x80   a literal (the shader is pure ASCII)
    byte >= 0x80  a match; with w = ((b & 0x7f) << 8) | next byte the copy is
                  w & 15 + 3 bytes long and starts w >> 4 + 1 bytes back
    byte == 0     end of stream (the decoder writes the terminating NUL)

The parse is optimal rather than greedy: a shortest-path search over the
byte offsets with a 1 byte literal and a 2 byte match as the two edge costs.
Greedy matching loses about one percent on this kind of text, which is worth
having when every byte of the 4096 has to be earned.
"""
import re
import sys

MAX_OFF = 2048
MAX_LEN = 18
MIN_LEN = 3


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
        raise SystemExit("pack4k: minifier would merge two operators into ++/--")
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
    # the walk goes backwards, so both the token order and the two bytes of a
    # match token come out reversed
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
    """Reference decoder -- must mirror demo4k_init() exactly."""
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
    src = open(sys.argv[1]).read()
    m = minify(src)
    plain = m.encode()
    if any(c == 0 or c >= 0x80 for c in plain):
        raise SystemExit("pack4k: the shader must be plain ASCII")
    packed = lzss(plain) + b"\0"
    if len(packed) >= len(plain) + 1:
        packed = plain + b"\0"          # no gain: store it verbatim
    if unpack(packed) != plain:
        raise SystemExit("pack4k: round trip check failed")
    open(sys.argv[2], "wb").write(packed)
    print("pack4k: %d bytes of GLSL -> %d minified -> %d packed" %
          (len(src), len(plain), len(packed)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
