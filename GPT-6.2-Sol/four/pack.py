"""Pack a flat x86-64 payload and link a minimal native ELF around it.

The stream uses LZ backreferences and adaptive binary range coding. The ELF
imports only dlsym. SDL2 is loaded by the system linker through DT_NEEDED.
"""
from collections import defaultdict
from math import log2
from pathlib import Path
from struct import pack
import os
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
BUILD = ROOT / ".build"
SIZE = 4096
BASE = 0x400000
PROBABILITIES = 2048
LITERALS = 256


class RangeEncoder:
    def __init__(self):
        self.low = 0
        self.range = 0xFFFFFFFF
        self.pending = 1
        self.cache = 0
        self.output = bytearray()
        self.prob = [1024] * PROBABILITIES

    def shift(self):
        low = self.low & 0xFFFFFFFF
        carry = self.low >> 32
        if low < 0xFF000000 or carry:
            self.output.append((self.cache + carry) & 255)
            self.output.extend(bytes([(255 + carry) & 255]) * (self.pending - 1))
            self.cache = low >> 24
            self.pending = 0
        self.pending += 1
        self.low = (low << 8) & 0xFFFFFFFF

    def bit(self, context, bit):
        p = self.prob[context]
        bound = (self.range >> 11) * p
        if bit:
            self.low += bound
            self.range -= bound
            self.prob[context] -= p >> 5
        else:
            self.range = bound
            self.prob[context] += (2048 - p) >> 5
        if self.range < 1 << 24:
            self.range <<= 8
            self.shift()

    def number(self, context, value):
        width = value.bit_length() - 1
        for bit in range(width):
            self.bit(context + bit, 1)
        self.bit(context + width, 0)
        for bit in range(width - 1, -1, -1):
            self.bit(context + 16 + bit, (value >> bit) & 1)

    def literal(self, context, value):
        prefix = 1
        for shift in range(7, -1, -1):
            bit = (value >> shift) & 1
            self.bit(context + prefix, bit)
            prefix = (prefix << 1) | bit

    def finish(self):
        for unused in range(5):
            self.shift()
        assert not self.output[0]
        return self.output[1:]


def candidates(data):
    """Collect nearby possible matches at each offset."""
    index = defaultdict(list)
    for offset in range(len(data)):
        key = data[offset:offset + 2]
        entries = index[key]
        found = {}
        for previous in reversed(entries[-300:]):
            end = 2
            while offset + end < len(data) and data[previous + end] == data[offset + end]:
                end += 1
            for size in range(2, end + 1):
                if size not in found:
                    found[size] = offset - previous
        yield found
        entries.append(offset)


def compress(data):
    """Choose backreferences with a backward dynamic program."""
    options = list(candidates(data))
    total = [0] * (len(data) + 1)
    plan = [(1, 0)] * len(data)
    for offset in range(len(data) - 1, -1, -1):
        total[offset] = total[offset + 1] + 5.5
        for size, distance in options[offset].items():
            price = 3.4 + log2(size - 1) + log2(distance)
            price += total[offset + size]
            if price < total[offset]:
                total[offset] = price
                plan[offset] = size, distance

    coder = RangeEncoder()
    offset = 0
    while offset < len(data):
        size, distance = plan[offset]
        coder.bit(0, bool(distance))
        if distance:
            coder.number(1, size - 1)
            coder.number(33, distance)
        else:
            previous = data[offset - 1] if offset else 0
            coder.literal(LITERALS + (previous >> 6) * 256, data[offset])
        offset += size
    return coder.finish()


def aligned(value, alignment=8):
    return (value + alignment - 1) & -alignment


def phdr(kind, flags, offset, size, memory, alignment):
    return pack("<IIQQQQQQ", kind, flags, offset, BASE + offset, BASE + offset,
                size, memory, alignment)


def emit(payload, output):
    compressed = compress(payload)
    interp = b"/lib64/ld-linux-x86-64.so.2\0"
    names = b"\0libSDL2-2.0.so.0\0dlsym\0"
    interp_at = 64 + 3 * 56
    strings_at = interp_at + len(interp)
    symbols_at = aligned(strings_at + len(names))
    slot_at = symbols_at + 48
    reloc_at = slot_at + 8
    dynamic_at = reloc_at + 24
    dynamic = b"".join(pack("<QQ", tag, value) for tag, value in (
        (1, 1),                    # DT_NEEDED
        (5, BASE + strings_at),   # DT_STRTAB
        (6, BASE + symbols_at),   # DT_SYMTAB
        (7, BASE + reloc_at),     # DT_RELA
        (8, 24),                   # DT_RELASZ
        (9, 24),                   # DT_RELAENT
        (10, len(names)),          # DT_STRSZ
        (11, 24),                  # DT_SYMENT
        (0, 0),                    # DT_NULL
    ))
    entry_at = dynamic_at + len(dynamic)
    subprocess.run([
        "gcc", "-Oz", "-ffreestanding", "-fno-pie", "-fno-stack-protector",
        "-fno-asynchronous-unwind-tables", "-fno-unwind-tables",
        "-falign-functions=1", "-fno-align-jumps", "-fno-align-loops",
        "-fno-reorder-blocks", "-fno-tree-loop-distribute-patterns",
        "-c", str(ROOT / "unpack.c"), "-o", str(BUILD / "unpack.o")
    ], check=True)
    subprocess.run([
        "ld", "--oformat=binary", "-T", str(ROOT / "unpack.ld"),
        "--defsym", f"entry_address={BASE + entry_at}",
        "--defsym", f"find_symbol={BASE + slot_at}",
        "--defsym", f"payload_length={len(payload)}",
        str(BUILD / "unpack.o"), "-o", str(BUILD / "unpack")
    ], check=True)
    stub = (BUILD / "unpack").read_bytes()
    used = entry_at + len(stub) + len(compressed)
    print(f"4k native image uses {used} bytes ({entry_at} ELF, "
          f"{len(stub)} decoder, {len(compressed)} stream)")
    if used > SIZE:
        raise SystemExit(f"4k image exceeds {SIZE} bytes")
    header = pack("<16sHHIQQQIHHHHHH", b"\x7fELF\x02\x01\x01", 2, 62, 1,
                  BASE + entry_at, 64, 0, 0, 64, 56, 3, 0, 0, 0)
    header += phdr(3, 4, interp_at, len(interp), len(interp), 1)
    header += phdr(1, 7, 0, SIZE, SIZE + 0x4000, 0x1000)
    header += phdr(2, 6, dynamic_at, len(dynamic), len(dynamic), 8)
    image = (header + interp + names).ljust(symbols_at, b"\0")
    image += bytes(24)
    image += pack("<IBBHQQ", names.index(b"dlsym"), 0x12, 0, 0, 0, 0)
    image += bytes(8)
    image += pack("<QQq", BASE + slot_at, (1 << 32) | 6, 0)
    image += dynamic + stub + compressed
    assert len(image) == used
    temporary = output.with_suffix(".new")
    temporary.write_bytes(image.ljust(SIZE, b"\0"))
    os.chmod(temporary, 0o755)
    temporary.replace(output)


if __name__ == "__main__":
    emit(Path(sys.argv[1]).read_bytes(), Path(sys.argv[2]))
