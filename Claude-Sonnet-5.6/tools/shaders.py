#!/usr/bin/env python3
"""Turn GLSL sources into a C header.

usage: shaders.py [-m] OUT.h NAME=file.glsl ...
       shaders.py -r OUTDIR file.glsl ...

With -m the sources are minified together (shared identifier map, so names
stay consistent across the strings handed to the same program).  With -r the
minified sources are written as raw files OUTDIR/<stem>.min (for .incbin).
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))


def c_string(s):
    out = ['"']
    for ch in s:
        if ch == "\\":
            out.append("\\\\")
        elif ch == '"':
            out.append('\\"')
        elif ch == "\n":
            out.append('\\n"\n"')
        elif 32 <= ord(ch) < 127:
            out.append(ch)
        elif ch == "\t":
            out.append(" ")
        else:
            raise SystemExit("non-ascii character in shader: %r" % ch)
    out.append('"')
    return "".join(out)


def main(argv):
    minify = False
    if argv and argv[0] == "-r":
        import glslmin
        outdir, files = argv[1], argv[2:]
        texts = glslmin.minify([open(f).read() for f in files])
        for f, t in zip(files, texts):
            stem = os.path.splitext(os.path.basename(f))[0]
            with open(os.path.join(outdir, stem + ".min"), "w") as out:
                out.write(t)
        return
    if argv and argv[0] == "-m":
        minify = True
        argv = argv[1:]
    out, pairs = argv[0], argv[1:]
    names, texts = [], []
    for p in pairs:
        name, path = p.split("=", 1)
        names.append(name)
        with open(path) as f:
            texts.append(f.read())
    if minify:
        import glslmin
        texts = glslmin.minify(texts)
        # the strings are concatenated by GL: a following one may start with '#'
        texts = [t if t.endswith("\n") else t + "\n" for t in texts]
    else:
        # strip non-ascii characters that may appear in comments
        texts = [t.encode("ascii", "replace").decode() for t in texts]
    with open(out, "w") as f:
        for n, t in zip(names, texts):
            f.write("static const char %s[] =\n%s;\n" % (n, c_string(t)))


if __name__ == "__main__":
    main(sys.argv[1:])
