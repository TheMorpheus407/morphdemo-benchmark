#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
shopt -s nullglob

build="$PWD/sixtyfour/build"
mkdir -p "$build"
export TMPDIR="$build"

sdl_headers=(/nix/store/*sdl2*-dev/include/SDL2)
gl_headers=(/nix/store/*libglvnd*-dev/include)
sdl_include=${SDL2_INCLUDE:-${sdl_headers[0]:-/usr/include/SDL2}}
gl_include=${GL_INCLUDE:-${gl_headers[0]:-/usr/include}}
IFS=: read -r -a nix_libraries <<< "${NIX_LD_LIBRARY_PATH:-}"
library_paths=()
for directory in "${nix_libraries[@]}" /run/current-system/sw/share/nix-ld/lib /run/current-system/sw/lib; do
    if [[ -d "$directory" ]]; then library_paths+=("-L$directory"); fi
done

python3 sixtyfour/embed.py "$build/shaders.h"
"${CC:-gcc}" -std=c11 -Os -s -Wall -Wextra -Wpedantic -Wno-overlength-strings \
    -ffunction-sections -fdata-sections -fno-asynchronous-unwind-tables \
    -I"$build" -I"$sdl_include" -I"$gl_include" \
    sixtyfour/scene.c sixtyfour/score.c "${library_paths[@]}" \
    -Wl,--gc-sections,--build-id=none \
    -Wl,--dynamic-linker=/lib64/ld-linux-x86-64.so.2 \
    -l:libSDL2-2.0.so.0 -l:libGL.so.1 -lm -o "$build/faultline"
patchelf --set-interpreter /lib64/ld-linux-x86-64.so.2 --remove-rpath "$build/faultline"
python3 - "$build/faultline" <<'PY'
import sys
from pathlib import Path

elf = Path(sys.argv[1]).read_bytes()
size = 65536
if len(elf) > size:
    raise SystemExit(f"64K ELF is {len(elf)} bytes")
output = Path("morphdemo-64k")
output.write_bytes(elf.ljust(size, b"\0"))
output.chmod(0o755)
PY
