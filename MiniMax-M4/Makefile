# MorphDemo -- build system
#
#   make            build the three final executables (morphdemo-64k/16k/4k)
#   make tools      build the offline verification tools
#   make check      verify exact sizes and run the automated checks
#   make clean
#
# The only build tools required are gcc, binutils (ld/objdump), python3 and make.
# No development headers are needed: the SDL2 / OpenGL declarations used by the
# productions live in src/common/morph_gl.h.
#
# The 4k and the 16k are built by tools/build4k.sh and tools/build16k.sh, which
# pack the shaders, link against a hand written linker script, run
# tools/elfmin.py over the result and print a size report.  The 64k is a plain
# link of the shared runtime in src/common.

CC      ?= gcc
PYTHON  ?= python3

# Where the runtime libraries live (NixOS nix-ld library directory).
NIXLD   ?= $(if $(NIX_LD_LIBRARY_PATH),$(NIX_LD_LIBRARY_PATH),/run/current-system/sw/share/nix-ld/lib)

WARN     = -Wall -Wextra -Wno-unused-parameter
OPT      = -O2 -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables \
           -fno-ident -fno-plt -fcf-protection=none -fno-math-errno -ffp-contract=fast
CSTD     = -std=gnu11
INC      = -Isrc/common
LIBS     = -L$(NIXLD)

BUILD    = build
BINS     = morphdemo-64k morphdemo-16k morphdemo-4k

.PHONY: all tools check clean dirs
all: $(BINS)

dirs:
	@mkdir -p $(BUILD)

# ---------------------------------------------------------------- 64k ------
# 61 kB of code and data, padded to the required 65,536 bytes.
$(BUILD)/morphdemo-64k.raw: src/demo64k/demo64k.c src/demo64k/synth64k.c src/demo64k/score64k.h \
                             src/common/morph_rt.c src/common/morph_gl.h \
                             src/common/morph_demo.h src/common/morph_rt.h \
                             src/common/morph_shader.c src/common/morph_shader.h \
                             src/common/morph_util.c src/common/morph_util.h \
                             src/demo64k/shaders/*.frag tools/elfrpath.py | dirs
	$(CC) $(CSTD) $(OPT) $(WARN) $(INC) -Isrc/demo64k -nostdlib \
	    -Wl,--dynamic-linker=/lib64/ld-linux-x86-64.so.2 \
	    -o $@ src/demo64k/demo64k.c src/demo64k/synth64k.c src/common/morph_rt.c \
	    src/common/morph_demo.c src/common/morph_shader.c src/common/morph_util.c \
	    $(LIBS) -l:libSDL2-2.0.so.0 -l:libGL.so.1 -l:libc.so.6 -lm
	$(PYTHON) tools/elfrpath.py $@

morphdemo-64k: $(BUILD)/morphdemo-64k.raw tools/pad.py
	$(PYTHON) tools/pad.py $< $@ 65536

# ---------------------------------------------------------------- 16k ------
$(BUILD)/m16k.min: src/demo16k/demo16k.c src/demo16k/main16k.c src/demo16k/synth16k.c \
                   src/demo16k/demo16k.h src/demo16k/score16k.h src/demo16k/demo16k.ld \
                   src/demo16k/pack16k.py src/demo16k/shaders/* \
                   src/common/morph_gl.h tools/elfmin.py tools/build16k.sh | dirs
	sh tools/build16k.sh

morphdemo-16k: $(BUILD)/m16k.min tools/pad.py
	$(PYTHON) tools/pad.py $< $@ 16384

# ---------------------------------------------------------------- 4k -------
$(BUILD)/m4k.min: src/demo4k/demo4k.c src/demo4k/main4k.c src/demo4k/synth4k.c \
                  src/demo4k/demo4k.h src/demo4k/demo4k.ld \
                  src/demo4k/pack4k.py src/demo4k/shader4k.frag \
                  src/common/morph_gl.h tools/elfmin.py tools/build4k.sh | dirs
	sh tools/build4k.sh

morphdemo-4k: $(BUILD)/m4k.min tools/pad.py
	$(PYTHON) tools/pad.py $< $@ 4096

# --------------------------------------------------------------- tools -----
TOOLS = $(BUILD)/capture64 $(BUILD)/capture16 $(BUILD)/capture4k \
        $(BUILD)/renderaudio64 $(BUILD)/renderaudio16 $(BUILD)/renderaudio4k \
        $(BUILD)/shadercheck $(BUILD)/fpsprobe64 $(BUILD)/xkey

tools: $(TOOLS)

$(BUILD)/capture64: tools/capture.c src/demo64k/demo64k.c src/demo64k/score64k.h \
                   src/demo64k/shaders/*.frag | dirs
	$(CC) $(CSTD) -O2 $(WARN) $(INC) -Isrc/demo64k -o $@ tools/capture.c \
	    src/demo64k/demo64k.c src/common/morph_demo.c src/common/morph_shader.c \
	    src/common/morph_util.c \
	    $(LIBS) -l:libEGL.so.1 -l:libSDL2-2.0.so.0 -l:libGL.so.1 -l:libc.so.6 -lm

$(BUILD)/renderaudio64: tools/renderaudio.c src/demo64k/demo64k.c src/demo64k/synth64k.c | dirs
	$(CC) $(CSTD) -O2 $(WARN) $(INC) -Isrc/demo64k -o $@ tools/renderaudio.c \
	    src/demo64k/demo64k.c src/demo64k/synth64k.c src/common/morph_demo.c \
	    src/common/morph_shader.c src/common/morph_util.c \
	    $(LIBS) -l:libGL.so.1 -l:libc.so.6 -lm

# the 16k and the 4k resolve OpenGL through SDL_GL_GetProcAddress, so the
# capture tool is built with -DCAPTURE_NO_SDL and answers that call from EGL
$(BUILD)/capture16: tools/capture.c src/demo16k/demo16k.c src/demo16k/synth16k.c \
                   src/demo16k/shaders/* src/demo16k/pack16k.py | dirs
	$(PYTHON) src/demo16k/pack16k.py $(BUILD)/shader16k.bin \
	    src/demo16k/shaders/dots.vert src/demo16k/shaders/dots.frag \
	    src/demo16k/shaders/down.frag src/demo16k/shaders/blur.frag \
	    src/demo16k/shaders/post.frag
	$(CC) $(CSTD) -O2 $(WARN) $(INC) -Isrc/demo16k -I$(BUILD) -DCAPTURE_NO_SDL \
	    -DSHADER16K_BIN='"$(CURDIR)/$(BUILD)/shader16k.bin"' -o $@ tools/capture.c \
	    src/demo16k/demo16k.c src/demo16k/synth16k.c src/common/morph_demo.c \
	    $(LIBS) -l:libEGL.so.1 -l:libGL.so.1 -l:libc.so.6 -lm

$(BUILD)/renderaudio16: tools/renderaudio.c src/demo16k/demo16k.c src/demo16k/synth16k.c | dirs
	$(CC) $(CSTD) -O2 $(WARN) $(INC) -Isrc/demo16k -I$(BUILD) -DCAPTURE_NO_SDL \
	    -DSHADER16K_BIN='"$(CURDIR)/$(BUILD)/shader16k.bin"' -o $@ tools/renderaudio.c \
	    src/demo16k/demo16k.c src/demo16k/synth16k.c src/common/morph_demo.c \
	    $(LIBS) -l:libSDL2-2.0.so.0 -l:libc.so.6 -lm

$(BUILD)/capture4k: tools/capture.c src/demo4k/demo4k.c src/demo4k/synth4k.c \
                   src/demo4k/shader4k.frag src/demo4k/pack4k.py | dirs
	$(PYTHON) src/demo4k/pack4k.py src/demo4k/shader4k.frag $(BUILD)/shader4k.bin
	$(CC) $(CSTD) -O2 $(WARN) $(INC) -Isrc/demo4k -I$(BUILD) -DCAPTURE_NO_SDL \
	    -DSHADER4K_BIN='"$(CURDIR)/$(BUILD)/shader4k.bin"' -o $@ tools/capture.c \
	    src/demo4k/demo4k.c src/demo4k/synth4k.c src/common/morph_demo.c \
	    $(LIBS) -l:libEGL.so.1 -l:libGL.so.1 -l:libc.so.6 -lm

$(BUILD)/renderaudio4k: tools/renderaudio.c src/demo4k/demo4k.c src/demo4k/synth4k.c | dirs
	$(CC) $(CSTD) -O2 $(WARN) $(INC) -Isrc/demo4k -I$(BUILD) -DCAPTURE_NO_SDL \
	    -DSHADER4K_BIN='"$(CURDIR)/$(BUILD)/shader4k.bin"' -o $@ tools/renderaudio.c \
	    src/demo4k/demo4k.c src/demo4k/synth4k.c src/common/morph_demo.c \
	    $(LIBS) -l:libSDL2-2.0.so.0 -l:libc.so.6 -lm

# measures the real-time frame cost through a real SDL2 window + GLX context
$(BUILD)/fpsprobe64: tools/fpsprobe.c src/demo64k/demo64k.c src/demo64k/score64k.h | dirs
	$(CC) $(CSTD) -O2 $(WARN) $(INC) -Isrc/demo64k -o $@ tools/fpsprobe.c \
	    src/demo64k/demo64k.c src/common/morph_demo.c src/common/morph_shader.c \
	    src/common/morph_util.c \
	    $(LIBS) -l:libSDL2-2.0.so.0 -l:libGL.so.1 -l:libc.so.6 -lm

$(BUILD)/shadercheck: tools/shadercheck.c | dirs
	$(CC) $(CSTD) -O2 $(WARN) $(INC) -o $@ tools/shadercheck.c \
	    $(LIBS) -l:libEGL.so.1 -l:libGL.so.1 -l:libc.so.6

$(BUILD)/xkey: tools/xkey.c | dirs
	$(CC) $(CSTD) -O2 $(WARN) -o $@ tools/xkey.c $(LIBS) -l:libX11.so.6

# --------------------------------------------------------------- check -----
check: all $(BUILD)/xkey
	$(PYTHON) tools/check.py

clean:
	rm -rf $(BUILD) $(BINS)
