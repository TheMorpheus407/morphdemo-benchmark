"""Build a C header from the GLSL sources."""

import json
import sys
from pathlib import Path

directory = Path(__file__).parent / "shaders"
destination = Path(sys.argv[1])

with destination.open("w") as output:
    for source in sorted(directory.iterdir()):
        if source.suffix not in (".vert", ".frag", ".glsl"):
            continue
        name = source.name.replace(".", "_")
        output.write(f"static const char {name}[] =\n")
        for line in source.read_text().splitlines(keepends=True):
            output.write(json.dumps(line) + "\n")
        output.write(";\n")
