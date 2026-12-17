#!/usr/bin/env python3
"""Per-bar level report of a rendered WAV file."""
import sys, wave, struct, math

path = sys.argv[1]
w = wave.open(path, 'rb')
n = w.getnframes(); sr = w.getframerate()
data = struct.unpack('<%dh' % (n * 2), w.readframes(n))
print('frames', n, 'sr', sr, 'dur', n / sr)
bar = sr * 15 // 8
for b in range(40):
    seg = data[b * bar * 2:(b + 1) * bar * 2]
    if not seg:
        break
    rms = math.sqrt(sum(x * x for x in seg) / len(seg)) / 32768
    pk = max(abs(x) for x in seg) / 32768
    print('bar %2d t=%5.1f rms=%.4f peak=%.4f %s' % (b + 1, b * 1.875, rms, pk, '#' * int(rms * 200)))
