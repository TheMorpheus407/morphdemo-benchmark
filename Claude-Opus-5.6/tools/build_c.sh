#!/usr/bin/env bash
# build_c.sh name size main.c imports.txt "shader=file ..." [pack options] - compile a C payload and pack it
set -e; root=$(cd "$(dirname "$0")/.." && pwd); cd "$root"; export NIX_HARDENING_ENABLE=
n=$1 size=$2 main=$3 imp=$4 sh=$5; shift 5; b=build/$n; mkdir -p $b
python3 tools/imports.py $imp $b; python3 tools/embed.py $b/shaders.h $sh
gcc -Os -std=gnu11 -march=x86-64-v2 -I$b -c $main -fno-pic -no-pie -ffreestanding -fno-asynchronous-unwind-tables -fno-stack-protector -fcf-protection=none -fomit-frame-pointer -ffast-math -fno-ident -w ${DEV:+-DDEV} -o $b/main.o
gcc -c $b/imports.S -o $b/imports.o; gcc -c -Wa,--defsym,DT_DEBUG_VALUE=0x400168 src/common/start.S -o $b/start.o
ld -z noexecstack --no-warn-rwx-segments -T src/common/payload.ld $b/start.o $b/main.o $b/imports.o -o $b/payload.elf; objcopy -O binary -j .payload $b/payload.elf $b/payload.bin
python3 tools/mkexe.py $b/payload.bin $b/$n $size $b "$@"
