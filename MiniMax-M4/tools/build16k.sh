#!/bin/sh
# tools/build16k.sh -- one-shot build of the 16k production with a size report.
set -e
cd "$(dirname "$0")/.."
mkdir -p build
# the runtime libraries live in the nix-ld directory on this machine
NIXLD="${NIX_LD_LIBRARY_PATH:-/run/current-system/sw/share/nix-ld/lib}"
python3 src/demo16k/pack16k.py build/shader16k.bin \
    src/demo16k/shaders/dots.vert src/demo16k/shaders/dots.frag \
    src/demo16k/shaders/down.frag src/demo16k/shaders/blur.frag \
    src/demo16k/shaders/post.frag

CFLAGS="-std=gnu11 -Os -flto -fomit-frame-pointer \
    -fno-tree-loop-im -fno-move-loop-invariants \
    -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables \
    -fno-ident -fno-plt -fcf-protection=none -fno-math-errno -ffp-contract=fast \
    -Isrc/common -Isrc/demo16k -Ibuild -nostdlib"

gcc $CFLAGS -DSHADER16K_BIN="\"$PWD/build/shader16k.bin\"" \
    -T src/demo16k/demo16k.ld \
    -Wl,--hash-style=sysv,--dynamic-linker=/lib64/ld-linux-x86-64.so.2,--allow-shlib-undefined \
    -o build/m16k.elf src/demo16k/demo16k.c src/demo16k/main16k.c src/demo16k/synth16k.c \
    -L"$NIXLD" -l:libSDL2-2.0.so.0

python3 tools/elfmin.py build/m16k.elf build/m16k.min --report
echo "--- per function ---"
nm -S --defined-only build/m16k.elf | sort -k1 | grep -v " [bBdD] " || true
echo "--- addr32 prefixes: $(objdump -d --no-show-raw-insn build/m16k.elf | grep -c addr32 || true)"
