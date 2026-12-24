#!/usr/bin/env python3
"""sheet.py out.png cols width frame.ppm... - contact sheet of captured frames with time labels"""
import sys
from PIL import Image, ImageDraw
out, cols, w = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]); fs = sorted(sys.argv[4:])
h = w * 9 // 16; rows = (len(fs) + cols - 1) // cols
S = Image.new("RGB", (cols * w, rows * h))
for i, f in enumerate(fs):
    im = Image.open(f).convert("RGB").resize((w, h), Image.LANCZOS); d = ImageDraw.Draw(im)
    try: t = "%.2f" % (int(f.split("_")[-1].split(".")[0]) / 1000)
    except ValueError: t = f
    d.rectangle((0, 0, 7 * len(t) + 4, 13), fill=(0, 0, 0)); d.text((3, 1), t, fill=(255, 255, 0)); S.paste(im, (i % cols * w, i // cols * h))
S.save(out)
