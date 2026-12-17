export TMPDIR := $(CURDIR)/.build
export PYTHONDONTWRITEBYTECODE := 1
export __GL_SHADER_DISK_CACHE := 0
export MESA_SHADER_CACHE_DISABLE := true
CC = gcc
CFLAGS = -std=gnu11 -Os -march=x86-64-v3 -ffast-math -fno-stack-protector -fno-asynchronous-unwind-tables -fno-pie -fno-ident -fno-unwind-tables -fno-builtin-printf -Wall -I.build -Icommon
LIBS = -L/run/current-system/sw/share/nix-ld/lib -l:libSDL2-2.0.so.0 -l:libpulse-simple.so.0 -l:libGL.so.1 -l:libEGL.so.1 -l:libm.so.6 -l:libc.so.6 $(shell gcc -print-libgcc-file-name)
LDFLAGS = --allow-shlib-undefined -s --hash-style=gnu -z noseparate-code -z norelro --dynamic-linker=/lib64/ld-linux-x86-64.so.2
.PHONY: all clean tiny
all: morphdemo-64k morphdemo-16k tiny
tiny: | .build
	$(MAKE) -C tiny
.build:
	mkdir -p $@
.build/%.o: common/%.S | .build
	$(CC) -c -o $@ $<
.build/encode: common/range.c | .build
	$(CC) -O3 -march=x86-64-v3 -DENCODE -o $@ $<
.build/range.o: common/range.c | .build
	$(CC) $(CFLAGS) -Oz -ffreestanding -c -o $@ $<
PACK = common/pack.py common/pack.ld .build/encode .build/range.o .build/start.o
morphdemo-64k: .build/grand $(PACK)
	python3 common/pack.py $< 65536 $@
morphdemo-16k: .build/medium $(PACK)
	python3 common/pack.py $< 16384 $@
.build/grand.o .build/grand.preview: grand/brush.c grand/garden.c grand/flight.c grand/signature.c grand/gate.c
.SECONDARY:
.SECONDEXPANSION:
.build/%.h: %/shaders.py common/shader.py $$(wildcard %/*.glsl) | .build
	python3 $< > $@
.build/%.o: %/show.c common/player.h common/api.h .build/%.h .build/entry.o | .build
	$(CC) $(CFLAGS) -c -o $@ $<
.build/%.score.o: %/score.c | .build
	$(CC) $(CFLAGS) -c -o $@ $<
.build/%: .build/%.o .build/%.score.o .build/entry.o
	ld $(LDFLAGS) -o $@ $^ $(LIBS)
.build/%.preview: %/show.c common/player.h common/api.h .build/%.h .build/entry.o | .build
	$(CC) $(CFLAGS) -DPREVIEW -c -o $@.o $<
	ld $(LDFLAGS) -o $@ $@.o .build/entry.o $(LIBS)
clean:
	python3 -c "from pathlib import Path; import shutil; shutil.rmtree('.build',ignore_errors=True); [Path(n).unlink(missing_ok=True) for n in ('morphdemo-64k','morphdemo-16k')]"
	TMPDIR="$(CURDIR)" $(MAKE) -C tiny clean
