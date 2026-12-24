#!/usr/bin/env python3
"""Contact sheet of captured PPM frames (test helper).

usage: sheet.py OUT.png [-c COLS] [-w THUMB_W] FILES...
"""
import os
import sys

from PIL import Image, ImageDraw


def main(a):
    out = a[0]
    a = a[1:]
    cols, tw = 3, 640
    while a and a[0] in ("-c", "-w"):
        if a[0] == "-c":
            cols = int(a[1])
        else:
            tw = int(a[1])
        a = a[2:]
    ims = []
    for p in sorted(a):
        im = Image.open(p).convert("RGB")
        th = round(im.height * tw / im.width)
        im = im.resize((tw, th), Image.LANCZOS)
        d = ImageDraw.Draw(im)
        label = os.path.splitext(os.path.basename(p))[0]
        d.rectangle([0, 0, 8 * len(label) + 8, 16], fill=(0, 0, 0))
        d.text((4, 2), label, fill=(255, 255, 0))
        ims.append(im)
    rows = (len(ims) + cols - 1) // cols
    th = ims[0].height
    sheet = Image.new("RGB", (cols * tw + (cols - 1) * 4, rows * th + (rows - 1) * 4), (60, 60, 60))
    for i, im in enumerate(ims):
        sheet.paste(im, ((i % cols) * (tw + 4), (i // cols) * (th + 4)))
    sheet.save(out)


if __name__ == "__main__":
    main(sys.argv[1:])
