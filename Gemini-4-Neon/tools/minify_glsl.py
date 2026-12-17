#!/usr/bin/env python3
"""Minify GLSL shader files into C string literal headers."""
import os
import re
import sys


def strip_comments(src: str) -> str:
    # Remove /* ... */ block comments
    src = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
    # Remove // line comments
    src = re.sub(r"//[^\n]*", "", src)
    return src


def minify_glsl(src: str) -> str:
    src = strip_comments(src)
    out_lines = []
    for raw_line in src.splitlines():
        line = raw_line.strip()
        if not line:
            continue
        if line.startswith("#"):
            # Keep preprocessor directives on separate lines
            line = re.sub(r"[ \t]+", " ", line)
            out_lines.append(line + "\n")
        else:
            # Collapse internal whitespace
            line = re.sub(r"[ \t]+", " ", line)
            # Remove spaces around punctuation/operators where safe
            line = re.sub(r"\s*([{}()\[\];,+\-*/=<>!&|^?:%])\s*", r"\1", line)
            out_lines.append(line)
    # Join non-preprocessor lines cleanly while ensuring directives start on new lines
    result = []
    for item in out_lines:
        if item.startswith("#"):
            if result and not result[-1].endswith("\n"):
                result.append("\n")
            result.append(item)
        else:
            if result and not result[-1].endswith("\n"):
                # Need space if previous ends with ident/num and current starts with ident/num
                prev_ch = result[-1][-1]
                cur_ch = item[0]
                if (prev_ch.isalnum() or prev_ch == "_") and (cur_ch.isalnum() or cur_ch == "_"):
                    result.append(" ")
            result.append(item)
    return "".join(result)


def to_c_string(name: str, text: str) -> str:
    escaped = (
        text.replace("\\", "\\\\")
        .replace('"', '\\"')
        .replace("\n", "\\n")
    )
    return f'static const char {name}[] = "{escaped}";\n'


def main() -> int:
    if len(sys.argv) < 3 or len(sys.argv) % 2 != 0:
        print(f"Usage: {sys.argv[0]} <out.h> <var1> <file1.glsl> [<var2> <file2.glsl> ...]", file=sys.stderr)
        return 2
    out_h = sys.argv[1]
    pairs = list(zip(sys.argv[2::2], sys.argv[3::2]))
    parts = ["/* Auto-generated minified GLSL header. Do not edit directly. */\n"]
    for var, path in pairs:
        with open(path, "r", encoding="utf-8") as f:
            raw = f.read()
        mini = minify_glsl(raw)
        parts.append(to_c_string(var, mini))
        print(f"[minify_glsl] {os.path.basename(path)}: {len(raw)}B -> {len(mini)}B")
    with open(out_h, "w", encoding="utf-8") as f:
        f.write("".join(parts))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
