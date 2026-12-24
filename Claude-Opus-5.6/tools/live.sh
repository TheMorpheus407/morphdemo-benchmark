#!/usr/bin/env bash
# live.sh exe tag [shots] - real-time run on the current display with audio capture; prints duration, exit code and frame statistics
root=$(cd "$(dirname "$0")/.." && pwd); exe=$1 tag=$2; d=$root/out/live; mkdir -p "$d/$tag"; rm -f "$d/$tag"/*
timeout 90 parec -d candidate.monitor --file-format=wav "$d/$tag/audio.wav" & p=$!; sleep .3
s=$(date +%s.%N); LD_PRELOAD=$root/build/livestat.so LIVE_LOG=$d/$tag/log LIVE_SHOTS=$3 LIVE_OUT=$d/$tag timeout 100 "$exe"; rc=$?; e=$(date +%s.%N); sleep .3; kill $p; wait $p 2>/dev/null
python3 - "$d/$tag/log" $s $e $rc $tag <<'PY'
import sys, struct
d = open(sys.argv[1], "rb").read(); t = struct.unpack("<%dd" % (len(d) // 8), d); dt = sorted(b - a for a, b in zip(t, t[1:])); n = len(dt)
print("%s: exit %s, wall time %.2f s, first frame after %.2f s, %d frames, %.1f fps, median %.1f ms, 99%% %.1f ms, max %.1f ms, >20ms: %d, >40ms: %d" % (sys.argv[5], sys.argv[4], float(sys.argv[3]) - float(sys.argv[2]), t[0], len(t), n / (t[-1] - t[0]), dt[n // 2] * 1e3, dt[int(n * .99)] * 1e3, dt[-1] * 1e3, sum(x > .020 for x in dt), sum(x > .040 for x in dt)))
PY
