#!/bin/sh
# MorphDemo - rebuild all three executables from source.
set -e
cd "$(dirname "$0")"
mkdir -p build

NL=/run/current-system/sw/share/nix-ld/lib
CC=gcc
COMMON="-Os -s -fno-stack-protector -fno-asynchronous-unwind-tables -fno-ident -fno-plt -ffunction-sections -fdata-sections -no-pie -nostartfiles"
LINK="-L$NL -l:libSDL2-2.0.so.0 -l:libGL.so.1 -l:libm.so.6 -Wl,--dynamic-linker=/lib64/ld-linux-x86-64.so.2 -Wl,--gc-sections -Wl,-z,norelro -Wl,--build-id=none -Wl,--hash-style=gnu"
PACKLINK="-L$NL -l:liblzma.so.5 -Wl,--dynamic-linker=/lib64/ld-linux-x86-64.so.2 -Wl,--gc-sections -Wl,-z,norelro -Wl,--build-id=none -Wl,--hash-style=gnu -Wl,--allow-shlib-undefined -Wl,-z,noexecstack -Wl,--no-warn-rwx-segments -Wl,-T,src/stub.ld"

stripelf() {
  objcopy --strip-section-headers "$1" "$1.tmp"
  mv "$1.tmp" "$1"
}

# ---- 64K: full production (VARIANT 0) ----
$CC $COMMON -DVARIANT=0 -o build/inner64 src/demo.c src/start.c $LINK
stripelf build/inner64
cp build/inner64 morphdemo-64k
truncate -s 65536 morphdemo-64k

# ---- 16K: full production (VARIANT 1) ----
$CC $COMMON -DVARIANT=1 -o build/inner16 src/demo.c src/start.c $LINK
stripelf build/inner16
cp build/inner16 morphdemo-16k
truncate -s 16384 morphdemo-16k

# ---- 4K: compact production, self-decompressing via in-memory ELF ----
$CC $COMMON -o build/inner4 src/mini.c src/start.c $LINK
stripelf build/inner4
xz -9e -c build/inner4 > build/payload
objcopy -I binary -O elf64-x86-64 -B i386 \
  --rename-section .data=.pay,alloc,load,readonly,data,contents \
  build/payload build/pay.o
$CC -Os -s -fno-stack-protector -fno-asynchronous-unwind-tables -fno-ident \
  -fno-plt -nostdlib -no-pie -o build/stub src/stub.c src/stub.S build/pay.o $PACKLINK
stripelf build/stub
cp build/stub morphdemo-4k
truncate -s 4096 morphdemo-4k

echo "Built:"
stat -c '  %n %s bytes' morphdemo-64k morphdemo-16k morphdemo-4k
test "$(stat -c %s morphdemo-64k)" = 65536
test "$(stat -c %s morphdemo-16k)" = 16384
test "$(stat -c %s morphdemo-4k)" = 4096
