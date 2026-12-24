#!/usr/bin/env bash
# kwin.sh W H SCALE cmd... - run cmd inside a private headless KWin (Wayland + XWayland, NVIDIA GPU); dev/test only
root=$(cd "$(dirname "$0")/.." && pwd); W=$1 H=$2 S=$3; shift 3
export XDG_RUNTIME_DIR=$root/out/xr; mkdir -p "$XDG_RUNTIME_DIR"; chmod 700 "$XDG_RUNTIME_DIR"; sock=wl-$$
env -u DISPLAY -u WAYLAND_DISPLAY KWIN_COMPOSE=O2 __EGL_VENDOR_LIBRARY_FILENAMES=/run/opengl-driver/share/glvnd/egl_vendor.d/10_nvidia.json __GLX_VENDOR_LIBRARY_NAME=nvidia \
  kwin_wayland --virtual --width "$W" --height "$H" --scale "$S" --xwayland --no-lockscreen --no-global-shortcuts --socket $sock > "$root/out/kwin.log" 2>&1 & k=$!
trap 'kill $k 2>/dev/null; wait $k 2>/dev/null' EXIT
for i in $(seq 100); do [ -S "$XDG_RUNTIME_DIR/$sock" ] && ls /tmp/.X11-unix | grep -qv X95 && break; sleep .1; done; sleep 1.5
x=$(ls -t /tmp/.X11-unix | grep -v X95 | head -1); export KW_DISPLAY=:${x#X} KW_WAYLAND=$sock
"$@"
