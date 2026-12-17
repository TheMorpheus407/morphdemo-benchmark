#!/usr/bin/env bash
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
cd "$here"
mkdir -p .build
export TMPDIR="$here/.build"
runtime=${MORPH_RUNTIME_LIB_DIR:-/run/current-system/sw/share/nix-ld/lib}
python3 embed.py .build/shaders.h
cc -I.build -std=c11 -Os -fno-plt -Wall -Wextra -Werror -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -Wl,-z,noseparate-code,--hash-style=gnu,--build-id=none,--dynamic-linker=/lib64/ld-linux-x86-64.so.2 -s \
    main.c -L"$runtime" -lSDL2 -lGL -lm -o .build/heliogram
patchelf --remove-rpath .build/heliogram
python3 package.py compress .build/heliogram .build/heliogram.deflate
cc -std=c11 -Os -Wall -Wextra -Werror -ffreestanding -fno-pie -fno-asynchronous-unwind-tables \
    -fno-unwind-tables -fno-stack-protector -c unpack.c -o .build/unpack.o
cc '-DPAYLOAD=".build/heliogram.deflate"' -c launch.S -o .build/launch.o
ld --build-id=none -s -T loader.ld .build/launch.o .build/unpack.o -o .build/packed
python3 package.py pad .build/packed ../morphdemo-16k
