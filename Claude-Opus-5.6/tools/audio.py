#!/usr/bin/env python3
"""audio.py in.wav out.png [bar_seconds] - numeric + visual analysis of a soundtrack (levels, spectrum balance, spectrogram)"""
import sys, struct, subprocess, re
import numpy as np
from PIL import Image, ImageDraw
def load(fn):
    d = open(fn, "rb").read(); i = d.index(b"fmt ") + 8; fmt, ch, sr = struct.unpack("<HHI", d[i:i + 8]); bits = struct.unpack("<H", d[i + 14:i + 16])[0]; j = d.index(b"data") + 8
    a = np.frombuffer(d[j:len(d) - (len(d) - j) % (ch * bits // 8)], {32: np.float32, 16: np.int16}[bits]).astype(np.float64).reshape(-1, ch); return sr, a / (32768 if bits == 16 else 1)
if __name__ == "__main__":
    sr, a = load(sys.argv[1]); bar = float(sys.argv[3]) if len(sys.argv) > 3 else 2.0; m = a.mean(1); n = len(m); db = lambda x: 20 * np.log10(np.maximum(x, 1e-9))
    print("length %.2f s, peak %.3f, nan %d, clipped samples %d, DC %.4f" % (n / sr, np.nanmax(np.abs(a)), np.isnan(a).sum(), (np.abs(a) > .999).sum(), m.mean()))
    r = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", sys.argv[1], "-af", "ebur128=peak=true", "-f", "null", "-"], capture_output=True, text=True).stderr
    print("ebur128:", " ".join(re.findall(r"(?:I|LRA|Peak):\s+-?[\d.]+ \w+", r[r.rfind("Summary"):])))
    side = (a[:, 0] - a[:, 1]) / 2; B = [(20, 60), (60, 120), (120, 250), (250, 500), (500, 1000), (1000, 2000), (2000, 4000), (4000, 8000), (8000, 16000)]
    print("bar   rms  peak side  | " + " ".join("%5d" % b[0] for b in B) + "  (dB per octave-ish band)")
    k = int(bar * sr)
    for i in range(0, n - k // 4, 2 * k):
        s = m[i:i + 2 * k]; F = np.abs(np.fft.rfft(s * np.hanning(len(s)))) / len(s) * 2; fr = np.fft.rfftfreq(len(s), 1 / sr)
        print("%3d %5.1f %5.1f %5.1f | " % (i // k, db(np.sqrt((s ** 2).mean())), db(np.abs(a[i:i + 2 * k]).max()), db(np.sqrt((side[i:i + 2 * k] ** 2).mean()))) + " ".join("%5.0f" % db(np.sqrt((F[(fr >= lo) & (fr < hi)] ** 2).sum())) for lo, hi in B))
    # log-frequency spectrogram
    W, H = 1600, 640; win = 8192; hop = max(1, (n - win) // W); S = np.zeros((H, W)); fr = np.fft.rfftfreq(win, 1 / sr); edges = np.geomspace(25, 18000, H + 1); hw = np.hanning(win)
    ix = np.clip(np.searchsorted(fr, edges), 1, len(fr) - 1)
    for x in range(W):
        F = np.abs(np.fft.rfft(m[x * hop:x * hop + win] * hw)) / win * 4; c = np.maximum.reduceat(F, np.minimum(ix[:-1], len(F) - 1)); S[:, x] = c
    v = np.clip((db(S) + 95) / 85, 0, 1)[::-1]; img = np.stack([np.clip(v * 2.2 - .5, 0, 1), np.clip(v * 1.7 - .75, 0, 1), np.clip(v * 1.6, 0, 1) * (1 - .6 * np.clip(v * 2 - 1, 0, 1))], -1)
    wf = Image.new("RGB", (W, H + 160)); wf.paste(Image.fromarray((img * 255).astype(np.uint8)), (0, 0)); dr = ImageDraw.Draw(wf)
    for x in range(W): s = a[x * n // W:(x + 1) * n // W]; dr.line((x, H + 80 - 78 * min(1, s.max()), x, H + 80 - 78 * max(-1, s.min())), fill=(90, 200, 255))
    for i in range(int(n / sr / bar) + 1): x = i * bar * sr / n * W; dr.line((x, 0, x, 6 if i % 4 else 14), fill=(255, 255, 255)); (i % 4 == 0) and dr.text((x + 2, 8), str(i), fill=(255, 255, 0))
    for f in (50, 100, 200, 500, 1000, 2000, 5000, 10000): y = H - np.log(f / 25) / np.log(18000 / 25) * H; dr.text((2, y - 6), str(f), fill=(160, 255, 160)); dr.line((0, y, 6, y), fill=(160, 255, 160))
    wf.save(sys.argv[2])
