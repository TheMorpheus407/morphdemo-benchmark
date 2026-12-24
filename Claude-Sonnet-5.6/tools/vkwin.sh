#!/bin/sh
# Test helper (not needed to build or run the demos): private virtual KWin +
# XWayland inside this workspace, mirroring the reference desktop stack.
#   [W=3840 H=2160] tools/vkwin.sh start|stop
ROOT=$(cd "$(dirname "$0")/.." && pwd)
RT="$ROOT/testrun/xrt"
case "$1" in
start)
  mkdir -p "$RT" "$ROOT/testrun/home"; chmod 700 "$RT"
  env -u DISPLAY -u WAYLAND_DISPLAY -u SDL_VIDEODRIVER XDG_RUNTIME_DIR="$RT" HOME="$ROOT/testrun/home" \
    setsid dbus-run-session -- kwin_wayland --virtual --width "${W:-1920}" --height "${H:-1080}" --socket morphtest \
    --xwayland --no-lockscreen --exit-with-session="sh -c 'env > $ROOT/testrun/kwin_env.txt; exec sleep 100000'" \
    > "$ROOT/testrun/kwin.log" 2>&1 &
  echo $! > "$ROOT/testrun/kwin.pid"
  for i in $(seq 50); do grep -q ^DISPLAY= "$ROOT/testrun/kwin_env.txt" 2>/dev/null && break; sleep 0.2; done
  grep -E '^(DISPLAY|WAYLAND_DISPLAY|XAUTHORITY)=' "$ROOT/testrun/kwin_env.txt"
  ;;
stop)
  [ -f "$ROOT/testrun/kwin.pid" ] && kill -- -"$(cat "$ROOT/testrun/kwin.pid")" 2>/dev/null
  rm -f "$ROOT/testrun/kwin.pid" "$ROOT/testrun/kwin_env.txt"
  ;;
*) echo "usage: $0 start|stop"; exit 1;;
esac
