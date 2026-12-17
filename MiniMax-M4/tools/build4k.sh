#!/bin/sh
# tools/build4k.sh -- one-shot build of the 4k production with a size report.
set -e
cd "$(dirname "$0")/.."
mkdir -p build
# the runtime libraries live in the nix-ld directory on this machine
NIXLD="${NIX_LD_LIBRARY_PATH:-/run/current-system/sw/share/nix-ld/lib}"
python3 src/demo4k/pack4k.py src/demo4k/shader4k.frag build/shader4k.bin

CFLAGS="-std=gnu11 -Os -flto -fomit-frame-pointer \
    -fno-tree-loop-im -fno-move-loop-invariants \
    -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables \
    -fno-ident -fno-plt -fcf-protection=none -fno-math-errno -ffp-contract=fast \
    -Isrc/common -Isrc/demo4k -Ibuild -nostdlib"

gcc $CFLAGS -DSHADER4K_BIN="\"$PWD/build/shader4k.bin\"" \
    -T src/demo4k/demo4k.ld \
    -Wl,--hash-style=sysv,--dynamic-linker=/lib64/ld-linux-x86-64.so.2,--allow-shlib-undefined \
    -o build/m4k.elf src/demo4k/demo4k.c src/demo4k/main4k.c src/demo4k/synth4k.c \
    -L"$NIXLD" -l:libSDL2-2.0.so.0

python3 tools/elfmin.py build/m4k.elf build/m4k.min --report
echo "--- per function ---"
nm -S --defined-only build/m4k.elf | sort -k1 | grep -v " [bBdD] " || true
echo "--- addr32 prefixes: $(objdump -d --no-show-raw-insn build/m4k.elf | grep -c addr32 || true)"
