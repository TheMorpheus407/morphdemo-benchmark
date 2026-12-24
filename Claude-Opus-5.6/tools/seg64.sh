#!/usr/bin/env bash
# seg64.sh out.png cols width fps "start:times" ... - capture independent segments of the 64k in parallel, one sheet
root=$(cd "$(dirname "$0")/.." && pwd); mkdir -p "$root/out"; out=$1 cols=$2 w=$3 fps=$4; shift 4; d=$(mktemp -d -p "$root/out" seg.XXXX); trap 'rm -rf "$d"' EXIT
for s in "$@"; do LD_PRELOAD="$root/build/fakesdl.so" SHIM_FPS=$fps SHIM_START=${s%%:*} SHIM_TIMES=${s#*:} SHIM_OUT="$d" timeout 55 "$root/build/64k/64k" 2>&1 | grep -E 'rror' & done; wait
python3 "$root/tools/sheet.py" "$out" "$cols" "$w" "$d"/*.ppm
