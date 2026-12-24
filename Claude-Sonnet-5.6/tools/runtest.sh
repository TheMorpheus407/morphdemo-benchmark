#!/bin/sh
# Test helper (not needed to build or run the demos): run one demo in real
# time on the private virtual display, record what reaches the audio sink and
# trace any process, network or file activity.
#   tools/runtest.sh ./morphdemo-4k [seconds-before-pressing-Escape]
ROOT=$(cd "$(dirname "$0")/.." && pwd)
BIN=$1
NAME=$(basename "$BIN")
OUT="$ROOT/testrun/rt/$NAME${2:+-esc}"
mkdir -p "$OUT"
export DISPLAY=:0 WAYLAND_DISPLAY=morphtest XDG_RUNTIME_DIR="$ROOT/testrun/xrt"
# like a real desktop session, so libraries need not autolaunch a session bus
export "$(grep '^DBUS_SESSION_BUS_ADDRESS=' "$ROOT/testrun/kwin_env.txt")"
unset SDL_VIDEODRIVER SDL_AUDIODRIVER
parec --device=candidate.monitor --format=float32le --rate=48000 --channels=2 --raw >"$OUT/sink.f32" &
REC=$!
sleep 0.5
if [ -n "$2" ]; then
    (sleep "$2"; python3 -I "$ROOT/tools/xkey.py" 0) &
fi
T0=$(date +%s.%N)
timeout 150 strace -f --seccomp-bpf -e trace=%network,execve,openat -o "$OUT/trace.txt" "$BIN" >"$OUT/log.txt" 2>&1
RC=$?
T1=$(date +%s.%N)
sleep 0.5
kill $REC 2>/dev/null
wait $REC 2>/dev/null
echo "$NAME: exit $RC after $(echo "$T1 $T0" | awk '{printf "%.2f", $1-$2}') s"
python3 -I - "$OUT" "$ROOT" <<'EOF'
import re, sys, collections
import numpy as np
out, root = sys.argv[1], sys.argv[2]
trace = open(out + "/trace.txt", errors="replace").read().splitlines()
execs = [m.group(1) for l in trace for m in [re.search(r'execve\("([^"]*)"', l)] if m]
print("  execve:", execs)
fam = collections.Counter(m.group(1) for l in trace for m in [re.search(r'\bsocket\((AF_\w+)', l)] if m)
print("  sockets:", dict(fam))
groups = collections.Counter()
other = set()
for l in trace:
    m = re.search(r'openat\([^,]*, "([^"]*)".*= (\d+)', l)
    if not m:
        continue
    p = m.group(1)
    top = "/".join(p.split("/")[:3]) if p.startswith(root) else "/".join(p.split("/")[:2])
    if p.startswith(("/nix/", "/proc/", "/sys/", "/dev/", "/etc/", "/run/", "/usr/")):
        groups[top] += 1
    else:
        other.add(p.replace(root, "."))
print("  opened:", dict(groups))
print("  opened elsewhere:", sorted(other)[:12], "(%d)" % len(other))
a = np.fromfile(out + "/sink.f32", np.float32)
a = a[: len(a) // 2 * 2].reshape(-1, 2)
loud = np.where(np.abs(a).max(1) > 1e-3)[0]
if len(loud):
    print("  audio at sink: %.2f s of sound, peak %.3f, rms %.3f" % (
        (loud[-1] - loud[0]) / 48000, np.abs(a).max(), np.sqrt((a[loud[0]:loud[-1]] ** 2).mean())))
else:
    print("  audio at sink: SILENT")
EOF
