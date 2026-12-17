from pathlib import Path
import struct
import sys
import zlib


def file_extent(elf):
    ident, kind, _, _, _, phoff, _, _, _, phentsz, phnum, *_ = struct.unpack_from(
        "<16sHHIQQQIHHHHHH", elf
    )
    if ident[:6] != b"\x7fELF\x02\x01" or kind not in (2, 3):
        raise ValueError("Expected an x86-64 little-endian executable")
    end = phoff + phnum * phentsz
    for index in range(phnum):
        _, _, offset, _, _, size, _, _ = struct.unpack_from(
            "<IIQQQQQQ", elf, phoff + index * phentsz
        )
        if size:
            end = max(end, offset + size)
    struct.pack_into("<Q", elf, 40, 0)
    struct.pack_into("<HHH", elf, 58, 0, 0, 0)
    return elf[:end]


mode, source, destination = sys.argv[1:4]
image = file_extent(bytearray(Path(source).read_bytes()))
if mode == "compress":
    encoder = zlib.compressobj(9, zlib.DEFLATED, -15, 9)
    content = len(image).to_bytes(3, "little") + encoder.compress(image) + encoder.flush()
    print(f"HELIOGRAM payload {len(image):,} → {len(content):,} bytes")
elif mode == "pad":
    if len(image) > 16384:
        raise SystemExit(f"HELIOGRAM executable exceeds 16384 bytes ({len(image)})")
    print(f"HELIOGRAM ELF {len(image):,} bytes before padding")
    content = image.ljust(16384, b"\0")
else:
    raise SystemExit("Expected compress or pad")

output = Path(destination)
if mode == "pad":
    temporary = output.with_suffix(".new")
    temporary.write_bytes(content)
    temporary.chmod(0o755)
    temporary.replace(output)
else:
    output.write_bytes(content)
