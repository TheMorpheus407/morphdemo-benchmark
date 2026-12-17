#!/usr/bin/env python3
"""Capture frames of a production and build a contact sheet PNG.

    sheet.py <capture-binary> <out.png> <t0> <t1> <count> [cols] [w] [h] [gl-mode]
"""
import os
import subprocess
import sys
import tempfile

cap, out, t0, t1, count = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], int(sys.argv[5])
cols = int(sys.argv[6]) if len(sys.argv) > 6 else 4
w = int(sys.argv[7]) if len(sys.argv) > 7 else 1920
h = int(sys.argv[8]) if len(sys.argv) > 8 else 1080
mode = sys.argv[9] if len(sys.argv) > 9 else ""

tmp = tempfile.mkdtemp(prefix="morph-sheet-")
cmd = [cap, os.path.join(tmp, "f"), str(w), str(h), t0, t1, str(count)]
if mode:
    cmd.append(mode)
subprocess.run(cmd, check=True)
rows = (count + cols - 1) // cols
tw, th = 1920 // cols, 1080 // cols
vf = "scale=%d:%d,tile=%dx%d" % (tw, th, cols, rows)
subprocess.run(["ffmpeg", "-v", "error", "-y", "-pattern_type", "glob", "-i",
                os.path.join(tmp, "f_*.ppm"), "-vf", vf, "-frames:v", "1", out], check=True)
print("sheet:", out, "frames:", count)
