"""Convert readable GLSL into an inline C string without layout whitespace."""
import json
import re
import sys
from pathlib import Path

source = Path(sys.argv[1]).read_text()
version, shader = source.split("\n", 1)
shader = re.sub(r"//[^\n]*|/\*.*?\*/", "", shader, flags=re.S)
shader = re.sub(r"\s+", " ", shader).strip()
shader = re.sub(r"\s*([{}();,=:+*/?<>\[\]-])\s*", r"\1", shader)
print(json.dumps(version + "\n" + shader))
