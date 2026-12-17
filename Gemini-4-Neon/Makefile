# MorphDemo — FROM NOISE TO ORDER
# Builds exact-size standalone Linux x86-64 executables:
#   morphdemo-4k  (4,096 bytes)
#   morphdemo-16k (16,384 bytes)
#   morphdemo-64k (65,536 bytes)

CC      := gcc
AS      := as
LD      := ld
OBJCOPY := objcopy
STRIP   := strip
PATCHELF:= patchelf
PYTHON  := python3

NIX_LD_LIB := /run/current-system/sw/share/nix-ld/lib
INTERP     := /lib64/ld-linux-x86-64.so.2

COMMON_CFLAGS := -Os -fno-plt -fomit-frame-pointer -fno-asynchronous-unwind-tables \
                 -fno-unwind-tables -fno-ident -fno-stack-protector \
                 -fno-pie -no-pie -nostdlib -Ibuild

COMMON_LDFLAGS := -Wl,--dynamic-linker=$(INTERP) \
                  -Wl,--build-id=none -Wl,--hash-style=gnu \
                  -Wl,-z,noseparate-code -Wl,-z,norelro \
                  -L$(NIX_LD_LIB)

STRIP_FLAGS := --strip-all -R .comment -R '.note*' -R '.eh_frame*'

.PHONY: all clean check-shaders

all: morphdemo-4k morphdemo-16k morphdemo-64k

build:
	@mkdir -p build

# --- Pure x86-64 LZMA1 self-extracting ELF stubs ---

build/stub.bin: src/packer/stub.S | build
	$(AS) --64 src/packer/stub.S -o build/stub.o
	$(LD) -Ttext=0x400078 -n build/stub.o -o build/stub.elf
	$(OBJCOPY) -O binary -j .text build/stub.elf $@

build/stub_4k.bin: src/packer/stub_4k.S | build
	$(AS) --64 src/packer/stub_4k.S -o build/stub_4k.o
	$(LD) -Ttext=0x400078 -n build/stub_4k.o -o build/stub_4k.elf
	$(OBJCOPY) -O binary -j .text build/stub_4k.elf $@

# --- 4K Intro: STATIC MONOLITH (exact 4,096 bytes) ---

build/shaders_4k.h: src/demo4k/shader.frag tools/minify_glsl.py | build
	$(PYTHON) tools/minify_glsl.py $@ SHADER_4K src/demo4k/shader.frag

build/demo4k.elf: src/demo4k/main.c src/common/mini_sdl_gl.h build/shaders_4k.h | build
	$(CC) $(COMMON_CFLAGS) src/demo4k/main.c $(COMMON_LDFLAGS) -lSDL2-2.0 -lGL -o $@
	$(PATCHELF) --remove-rpath $@
	$(STRIP) $(STRIP_FLAGS) $@

morphdemo-4k: build/stub_4k.bin build/demo4k.elf tools/pack_lzma.py
	$(PYTHON) tools/pack_lzma.py --lc0 build/stub_4k.bin build/demo4k.elf $@ 4096

# --- 16K Intro: CHLADNI FLORA (exact 16,384 bytes) ---

SHADERS_16K := src/demo16k/quad.vert src/demo16k/sim.frag src/demo16k/scene.frag \
               src/demo16k/bloom.frag src/demo16k/post.frag

build/shaders_16k.h: $(SHADERS_16K) tools/minify_glsl.py | build
	$(PYTHON) tools/minify_glsl.py $@ \
		SHADER_VERT_16K  src/demo16k/quad.vert \
		SHADER_SIM_16K   src/demo16k/sim.frag \
		SHADER_SCENE_16K src/demo16k/scene.frag \
		SHADER_BLOOM_16K src/demo16k/bloom.frag \
		SHADER_POST_16K  src/demo16k/post.frag

build/demo16k.elf: src/demo16k/main.c src/demo16k/synth.h src/common/mini_sdl_gl.h build/shaders_16k.h | build
	$(CC) $(COMMON_CFLAGS) -ffast-math src/demo16k/main.c $(COMMON_LDFLAGS) -lSDL2-2.0 -lGL -lm -o $@
	$(PATCHELF) --remove-rpath $@
	$(STRIP) $(STRIP_FLAGS) $@

morphdemo-16k: build/stub.bin build/demo16k.elf tools/pack_lzma.py
	$(PYTHON) tools/pack_lzma.py build/stub.bin build/demo16k.elf $@ 16384

# --- 64K Intro: ARCHITECT OF ENTROPY (exact 65,536 bytes) ---

SHADERS_64K := src/demo64k/quad.vert src/demo64k/particles.comp src/demo64k/scene.frag \
               src/demo64k/part.vert src/demo64k/part.frag src/demo64k/flare.frag \
               src/demo64k/bloom.frag src/demo64k/post.frag

build/shaders_64k.h: $(SHADERS_64K) tools/minify_glsl.py | build
	$(PYTHON) tools/minify_glsl.py $@ \
		SHADER_QUAD_64K  src/demo64k/quad.vert \
		SHADER_COMP_64K  src/demo64k/particles.comp \
		SHADER_SCENE_64K src/demo64k/scene.frag \
		SHADER_PVERT_64K src/demo64k/part.vert \
		SHADER_PFRAG_64K src/demo64k/part.frag \
		SHADER_FLARE_64K src/demo64k/flare.frag \
		SHADER_BLOOM_64K src/demo64k/bloom.frag \
		SHADER_POST_64K  src/demo64k/post.frag

build/demo64k.elf: src/demo64k/main.c src/demo64k/synth.h src/common/mini_sdl_gl.h build/shaders_64k.h | build
	$(CC) $(COMMON_CFLAGS) -ffast-math src/demo64k/main.c $(COMMON_LDFLAGS) -lSDL2-2.0 -lGL -lm -o $@
	$(PATCHELF) --remove-rpath $@
	$(STRIP) $(STRIP_FLAGS) $@

morphdemo-64k: build/stub.bin build/demo64k.elf tools/pack_lzma.py
	$(PYTHON) tools/pack_lzma.py build/stub.bin build/demo64k.elf $@ 65536

check-shaders:
	$(PYTHON) tools/check_glsl.py frag src/demo4k/shader.frag
	$(PYTHON) tools/check_glsl.py \
		vert src/demo16k/quad.vert frag src/demo16k/sim.frag \
		frag src/demo16k/scene.frag frag src/demo16k/bloom.frag frag src/demo16k/post.frag
	$(PYTHON) tools/check_glsl.py \
		vert src/demo64k/quad.vert comp src/demo64k/particles.comp \
		frag src/demo64k/scene.frag vert src/demo64k/part.vert \
		frag src/demo64k/part.frag frag src/demo64k/flare.frag \
		frag src/demo64k/bloom.frag frag src/demo64k/post.frag

clean:
	rm -rf build morphdemo-4k morphdemo-16k morphdemo-64k
