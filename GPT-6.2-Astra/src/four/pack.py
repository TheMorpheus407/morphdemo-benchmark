"""An adaptive binary rANS encoder for literals and LZ77 backward copies."""
import os
import struct
import subprocess
from pathlib import Path


def pack(data):
    entries = []
    probs = [2048] * 1024

    def bit(context, value):
        p = probs[context]
        entries.append((p, value))
        probs[context] = p + (((4096 if value else 15) - p) >> 4)

    def number(context, value):
        for digit in bin(value)[3:]:
            bit(context, 1)
            bit(context + 1, digit == '1')
            context = min(context + 2, (context // 32) * 32 + 28)
        bit(context, 0)

    # Reference every earlier triple, including overlaps inside a decoded match.
    precedents = [-1] * len(data)
    last = {}
    for i in range(len(data) - 2):
        key = data[i:i+3]
        precedents[i] = last.get(key, -1)
        last[key] = i

    def match(i):
        j = precedents[i]
        win, best = 0, 2
        for _ in range(112):
            if j < 0:
                break
            k = 3
            if i + best >= len(data):
                break
            if data[i+best] == data[j+best] or best == 2:
                while i+k < len(data) and data[i+k] == data[j+k]:
                    k += 1
                if k > best:
                    best, win = k, i-j
            if best > 256:
                break
            j = precedents[j]
        return best, win

    i = 0
    previous = 0
    while i < len(data):
        length, distance = match(i)
        if length == 3 and distance > 384:
            distance = 0
        if distance and i + 1 < len(data) and length < 256:
            ahead, near = match(i + 1)
            if ahead >= length + (2 if near < distance else 3):
                distance = 0
        bit(0, bool(distance))
        if distance:
            number(32, length-2)
            number(64, distance)
            i += length
        else:
            value = data[i]
            node = 1
            group = 256 + 256 * (previous >> 7)
            for shift in range(7, -1, -1):
                b = (value >> shift) & 1
                bit(group + node, b)
                node = node * 2 + b
            i += 1
        previous = data[i-1]

    state = 1 << 23
    suffix = bytearray()
    for p, value in reversed(entries):
        start, freq = (4096 - p, p) if value else (0, 4096 - p)
        while state >= (1 << 19) * freq:
            suffix.append(state & 255)
            state >>= 8
        state = (state // freq << 12) + state % freq + start
    return state.to_bytes(4, 'little') + bytes(reversed(suffix))


def trim(filename):
    """Drop the section table, which the runtime loader never consults."""
    buf = bytearray(Path(filename).read_bytes())
    off = struct.unpack_from('<Q', buf, 32)[0]
    size, num = struct.unpack_from('<HH', buf, 54)
    end = max(
        struct.unpack_from('<Q', buf, off+i*size+8)[0] +
        struct.unpack_from('<Q', buf, off+i*size+32)[0]
        for i in range(num)
        if struct.unpack_from('<I', buf, off+i*size)[0] == 1
        and struct.unpack_from('<Q', buf, off+i*size+32)[0] != 0)
    struct.pack_into('<Q', buf, 40, 0)
    struct.pack_into('<HHH', buf, 58, 0, 0, 0)
    return bytes(buf[:end])


def build_outer(inner: bytes, work: Path) -> bytes:
    """Return a native ELF containing the decoder and the packed native ELF."""
    src = Path(__file__).resolve().parent
    work = Path(work).resolve()
    work.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, TMPDIR=str(work))

    def run(*args):
        subprocess.run(args, cwd=work, env=env, check=True)

    (work / 'payload').write_bytes(pack(inner))
    (work / 'payload.S').write_text('.section .rodata\n.globl packed\npacked: .incbin "payload"\n.section .note.GNU-stack,"",@progbits\n')
    run('as', 'payload.S', '-o', 'payload.o')
    run('gcc', '-c', '-DOUTPUT_LEN='+str(len(inner)), src/'unpack.S', '-o', 'unpack.o')
    run('ld', '-s', '--build-id=none', '-T', src/'outer.ld',
        '-o', 'outer', 'unpack.o', 'payload.o')
    return trim(work/'outer')
