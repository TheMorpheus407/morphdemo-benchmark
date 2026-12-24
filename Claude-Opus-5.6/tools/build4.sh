#!/usr/bin/env bash
# build4.sh [pack options] - the final 4k: assembly host + minified shaders -> build/4k/morphdemo-4k
set -e; cd "$(dirname "$0")/.."; export NIX_HARDENING_ENABLE=; b=build/4k; mkdir -p $b
python3 - $b <<'PY'
import sys, re; sys.path.insert(0, "tools"); import glslmin; from imports import crc32c
b = sys.argv[1]; src = open("src/4k/intro.S").read(); names = []
for m in re.finditer(r"^\s*fn (\w+)", src, re.M):
    if m.group(1) not in names: names.append(m.group(1))
open(b + "/hashes.inc", "w").write("hashes:\n" + "".join("%s: .long 0x%08x\n" % (n, crc32c(n)) for n in names) + "hashes_end:\n")
o = open(b + "/shaders.inc", "w"); tot = []
for n in ("synth", "visual", "show"):
    s = glslmin.minify(glslmin.preprocess("src/4k/%s.glsl" % n)); tot.append(len(s)); open(b + "/%s.min.glsl" % n, "w").write(s)
    o.write('%s: .incbin "%s/%s.min.glsl"\n .byte 0\n' % (n, b, n))
print("  shaders: synth %d, visual %d, show %d chars; %d functions" % (*tot, len(names)))
PY
gcc -c -Wa,-I$b src/4k/intro.S -o $b/intro.o; python3 tools/mk4.py $b/morphdemo-4k $b $b/intro.o -- -c src/4k/pack.cfg -k 0x45d9f3b "$@"
