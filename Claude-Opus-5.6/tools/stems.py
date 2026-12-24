#!/usr/bin/env python3
"""stems.py synth.glsl seconds passes sections bar [common.glsl] - render every instrument block of a synth shader on its own
and print its level per 4-bar group plus its spectral centre of gravity.  Blocks start with a line '  // [name]' and end at the next one or at '// [end]'."""
import re, subprocess, sys, os, tempfile
from concurrent.futures import ThreadPoolExecutor
import numpy as np
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, root + "/tools"); from audio import load; import glslmin
src, sec, npass, secs, bar = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], float(sys.argv[5]); common = glslmin.preprocess(sys.argv[6]) if len(sys.argv) > 6 else ""
lines = glslmin.preprocess(src).splitlines(); blocks, cur = {}, None
for i, l in enumerate(lines):
    m = re.match(r"\s*// \[(\w+)\]", l)
    if m: cur = None if m.group(1) == "end" else m.group(1)
    elif cur: blocks.setdefault(cur, []).append(i)
os.makedirs(root + "/out", exist_ok=True)
def render(name):
    keep = [l if not any(i in b for n, b in blocks.items() if n != name and name != "mix") else "" for i, l in enumerate(lines)]
    d = tempfile.mkdtemp(dir=root + "/out"); f = d + "/s.glsl"; s = common + "\n".join(keep); s = re.sub(r"layout\(location=0\) uniform float T;[^\n]*", "layout(location=0) uniform int synthpass; uniform float T;", s) if common else s
    if common: s = re.sub(r"layout\(location=2\) uniform int pass;", "#define pass synthpass", s)
    open(f, "w").write(s); subprocess.run([root + "/build/synthrun", f, d + "/s.wav", sec, npass, secs], env=dict(os.environ, LD_PRELOAD=root + "/build/fakesdl.so"), capture_output=True, check=True); sr, a = load(d + "/s.wav"); subprocess.run(["rm", "-rf", d]); return name, sr, a
names = ["mix"] + list(blocks)
with ThreadPoolExecutor(3) as ex: res = list(ex.map(render, names))
db = lambda x: 20 * np.log10(max(x, 1e-6)); n = len(res[0][2]); g = int(bar * 4 * res[0][1])
print("%-9s" % "stem" + "".join("%7s" % ("b%d" % (i * 4)) for i in range((n + g - 1) // g)) + "   peak  centroid")
for name, sr, a in res:
    m = a.mean(1); F = np.abs(np.fft.rfft(m[: 2 ** 21] if len(m) > 2 ** 21 else m)) ** 2; fr = np.fft.rfftfreq(min(len(m), 2 ** 21), 1 / sr)
    print("%-9s" % name + "".join("%7.1f" % db(np.sqrt((a[i:i + g] ** 2).mean())) for i in range(0, n, g)) + "  %5.1f  %6.0f Hz" % (db(np.abs(a).max()), (F * fr).sum() / max(F.sum(), 1e-20)))
