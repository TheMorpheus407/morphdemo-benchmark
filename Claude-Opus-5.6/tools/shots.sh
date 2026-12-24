#!/usr/bin/env bash
# shots.sh <sheet.png> <cols> <width> <times> <jump 0|1> cmd...   - capture frames offscreen and build a contact sheet
set -e; root=$(cd "$(dirname "$0")/.." && pwd); mkdir -p "$root/out"; sheet=$1 cols=$2 w=$3 times=$4 jump=$5; shift 5
d=$(mktemp -d -p "$root/out" shots.XXXX); trap 'rm -rf "$d"' EXIT
env LD_PRELOAD="$root/build/fakesdl.so" SHIM_TIMES="$times" SHIM_OUT="$d" $([ "$jump" = 1 ] && echo SHIM_JUMP=1) "$@" || true
python3 "$root/tools/sheet.py" "$sheet" "$cols" "$w" "$d"/*.ppm
