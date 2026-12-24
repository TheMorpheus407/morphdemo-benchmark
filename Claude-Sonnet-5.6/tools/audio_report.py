#!/usr/bin/env python3
"""Loudness/clipping report and spectrogram for a raw float32 stereo dump.

usage: audio_report.py audio.f32 [spectrogram.png]
"""
import sys

import numpy as np
from PIL import Image, ImageDraw

SR = 48000


def main(path, png=None):
    a = np.fromfile(path, dtype=np.float32).reshape(-1, 2)
    print(f"duration {len(a) / SR:.2f}s  peak {np.abs(a).max():.3f}  nan {np.isnan(a).sum()}"
          f"  clipped(>0.999) {(np.abs(a) > 0.999).sum()}  dc {a.mean(0)}")
    for s in range(0, len(a) // SR, 2):
        x = a[s * SR:(s + 2) * SR]
        rms = 20 * np.log10(np.sqrt(np.mean(x ** 2)) + 1e-9)
        pk = 20 * np.log10(np.abs(x).max() + 1e-9)
        width = np.sqrt(np.mean((x[:, 0] - x[:, 1]) ** 2)) / (np.sqrt(np.mean(x ** 2)) + 1e-9)
        sp = np.abs(np.fft.rfft(x.mean(1) * np.hanning(len(x)))) ** 2
        f = np.fft.rfftfreq(len(x), 1 / SR)
        tot = sp.sum() + 1e-20
        bands = [sp[(f >= lo) & (f < hi)].sum() / tot for lo, hi in
                 ((20, 120), (120, 500), (500, 2000), (2000, 6000), (6000, 20000))]
        print(f"{s:3d}s rms {rms:6.1f} dB  peak {pk:5.1f}  width {width:4.2f}  "
              "sub/low/mid/himid/air " + " ".join(f"{b * 100:4.1f}" for b in bands))
    if png:
        n, hop = 4096, 2400
        m = a.mean(1)
        frames = np.array([np.abs(np.fft.rfft(m[i:i + n] * np.hanning(n)))
                           for i in range(0, len(m) - n, hop)])
        db = 20 * np.log10(frames + 1e-6)
        # log-frequency rows
        f = np.fft.rfftfreq(n, 1 / SR)
        rows = 400
        fl = np.geomspace(30, 18000, rows)
        img = np.zeros((rows, len(frames)))
        for k in range(len(frames)):
            img[:, k] = np.interp(fl, f, db[k])
        img = np.clip((img - db.max() + 80) / 80, 0, 1)[::-1]
        rgb = np.stack([img ** 0.8 * 255, img ** 1.6 * 255, img ** 3 * 255 + img * 60], -1)
        rgb = np.clip(rgb, 0, 255).astype(np.uint8)
        im = Image.fromarray(rgb)
        im = im.resize((max(im.width, 1240), rows), Image.NEAREST)
        d = ImageDraw.Draw(im)
        dur = len(a) / SR
        for s in range(0, int(dur), 4):
            x = int(s / dur * im.width)
            d.line([(x, rows - 8), (x, rows)], fill=(255, 255, 255))
            d.text((x + 2, rows - 12), str(s), fill=(255, 255, 255))
        for hz in (100, 1000, 10000):
            y = rows - 1 - int(np.log(hz / 30) / np.log(18000 / 30) * rows)
            d.text((2, y - 5), f"{hz}", fill=(0, 255, 0))
        im.save(png)


if __name__ == "__main__":
    main(*sys.argv[1:])
