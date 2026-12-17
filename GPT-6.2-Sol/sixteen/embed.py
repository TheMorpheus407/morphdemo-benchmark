from pathlib import Path
import json
import re
import sys

shader_root = Path(__file__).parent / "shaders"
with Path(sys.argv[1]).open("w") as output:
    for source in sorted(shader_root.iterdir()):
        contents = re.sub(r"//[^\n]*", "", source.read_text())
        name = source.name.replace(".", "_")
        output.write(f"static const char {name}[] =\n")
        for line in contents.splitlines():
            line = line.strip()
            if line:
                output.write(f"    {json.dumps(line + chr(10))}\n")
        output.write(";\n")
