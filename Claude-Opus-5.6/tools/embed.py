#!/usr/bin/env python3
"""embed.py out.h name=file.glsl ... - minify shaders and write them as C strings (name_glsl).
If the first one is called 'common' it is a prefix shared by all others and everything is renamed consistently."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import glslmin
o = open(sys.argv[1], "w"); items = [a.split("=") for a in sys.argv[2:]]; common = items[0][0] == "common"; tot = 0
srcs = [glslmin.preprocess(f) for n, f in items]
outs = glslmin.minify_set(srcs) if common else [glslmin.minify(s) for s in srcs]
for (n, f), s in zip(items, outs):
    tot += len(s); o.write("static const char %s_glsl[] =\n  \"%s\";\n" % (n, s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n")))
print("  shaders: %d chars minified (%s)" % (tot, ", ".join("%s %d" % (n, len(s)) for (n, f), s in zip(items, outs))))
