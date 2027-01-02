# MorphDemo — builds three standalone native Linux executables with exact sizes.
# Toolchain: gcc + GNU ld + python3 (all present in the supplied environment).
CC      = gcc
LD      = ld
PY      = python3
LIBDIR  ?= /run/current-system/sw/share/nix-ld/lib

CFLAGS  := -Os -fno-plt -fno-stack-protector -fno-asynchronous-unwind-tables \
           -fno-unwind-tables -fno-ident -fno-pie -fno-builtin -fno-math-errno \
           -fno-trapping-math -ffast-math
CFLAGS_STUB := -Os -fno-plt -fno-stack-protector -fno-asynchronous-unwind-tables \
           -fno-unwind-tables -fno-ident -fno-pie -fno-builtin
LDFLAGS := --hash-style=gnu -T common/tiny.ld -e _start --build-id=none \
           --no-eh-frame-hdr --allow-shlib-undefined --no-warn-rwx-segments \
           --dynamic-linker=/lib64/ld-linux-x86-64.so.2
# The Nix ld wrapper otherwise injects a RUNPATH; disable it so the ELF uses
# the plain /lib64 nix-ld interpreter resolution described by ENVIRONMENT.json.
LDENV   := NIX_DONT_SET_RPATH=1 NIX_DONT_SET_RPATH_x86_64_unknown_linux_gnu=1
LIBSDL  := $(LIBDIR)/libSDL2-2.0.so.0
LIBGL   := $(LIBDIR)/libGL.so.1
LIBM    := $(LIBDIR)/libm.so.6
LIBLZMA := $(LIBDIR)/liblzma.so.5

all: morphdemo-64k morphdemo-16k morphdemo-4k

build:
	mkdir -p build

build/start.o: common/start.S | build
	$(CC) -c $< -o $@

build/stub_start.o: common/stub_start.S | build
	$(CC) -c $< -o $@

# ---------- 64k : Lumen Forge ----------
build/shader64k.h: src/shader_64k.frag tools/embed_shader.py | build
	$(PY) tools/embed_shader.py $< $@

build/demo64k.o: src/demo64k.c build/shader64k.h | build
	$(CC) -c $(CFLAGS) -Ibuild $< -o $@

build/demo64k.elf: build/start.o build/demo64k.o | build
	$(LDENV) $(LD) $(LDFLAGS) build/start.o build/demo64k.o $(LIBSDL) $(LIBGL) $(LIBM) -o $@

morphdemo-64k: build/demo64k.elf tools/finalize_elf.py
	$(PY) tools/finalize_elf.py build/demo64k.elf $@ 65536

# ---------- 16k : Aether Bloom ----------
build/shader16k.h: src/shader_16k.frag tools/embed_shader.py | build
	$(PY) tools/embed_shader.py $< $@

build/demo16k.o: src/demo16k.c build/shader16k.h | build
	$(CC) -c $(CFLAGS) -Ibuild $< -o $@

build/demo16k.elf: build/start.o build/demo16k.o | build
	$(LDENV) $(LD) $(LDFLAGS) build/start.o build/demo16k.o $(LIBSDL) $(LIBGL) $(LIBM) -o $@

morphdemo-16k: build/demo16k.elf tools/finalize_elf.py
	$(PY) tools/finalize_elf.py build/demo16k.elf $@ 16384

# ---------- 4k : Signal Lattice (self-decompressing launcher) ----------
build/demo4k.o: src/demo4k.c | build
	$(CC) -c $(CFLAGS) $< -o $@

build/demo4k.elf: build/start.o build/demo4k.o | build
	$(LDENV) $(LD) $(LDFLAGS) build/start.o build/demo4k.o $(LIBSDL) $(LIBGL) -o $@

build/payload.h: build/demo4k.elf tools/pack_4k.py | build
	$(PY) tools/pack_4k.py $< $@

build/stub4k.o: src/stub4k.c build/payload.h | build
	$(CC) -c $(CFLAGS_STUB) -Ibuild $< -o $@

build/stub4k.elf: build/stub_start.o build/stub4k.o | build
	$(LDENV) $(LD) $(LDFLAGS) build/stub_start.o build/stub4k.o $(LIBLZMA) -o $@

morphdemo-4k: build/stub4k.elf tools/finalize_elf.py
	$(PY) tools/finalize_elf.py build/stub4k.elf $@ 4096

clean:
	rm -rf build morphdemo-64k morphdemo-16k morphdemo-4k

.PHONY: all clean
