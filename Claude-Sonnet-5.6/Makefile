# MORPH - three size-limited demos.  `make` builds all of them into the top
# directory; `make check` verifies that each loader reproduces its payload.
# Needs: gcc, GNU binutils, python3, make (all present on the reference host).

SHELL := /bin/sh
CC := gcc
PY := python3 -I -B
B := build
export NIX_HARDENING_ENABLE :=

DEMOS := 4k 16k 64k
SIZE_4k := 4096
SIZE_16k := 16384
SIZE_64k := 65536

# freestanding C for the 16k and 64k hosts
PAYLOAD_CFLAGS := -Os -std=gnu11 -Wall -ffreestanding -fno-builtin \
  -fno-tree-loop-distribute-patterns -fno-pic -fno-pie -fno-plt \
  -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables \
  -fcf-protection=none -fno-ident -fomit-frame-pointer -fno-math-errno \
  -ffunction-sections -fdata-sections -fmerge-all-constants

SHADERS_16k := common synth render post present
SHADERS_64k := common synth particles sky post present

all: $(DEMOS:%=morphdemo-%)

# ---------------------------------------------------------------- tools ----
$(B)/tools/pack: src/loader/pack.c | $(B)/tools
	$(CC) -O2 -mbmi2 -msse4.2 -mfma -ffp-contract=off -Wall $< -o $@ -lm -lpthread

$(B)/tools $(DEMOS:%=$(B)/%):
	mkdir -p $@

# ---------------------------------------------------- 4k: assembly host ----
$(B)/4k/common.min $(B)/4k/sim.min $(B)/4k/view.min &: \
    src/4k/common.glsl src/4k/sim.comp src/4k/view.frag tools/shaders.py tools/glslmin.py | $(B)/4k
	$(PY) tools/shaders.py -r $(B)/4k src/4k/common.glsl src/4k/sim.comp src/4k/view.frag

$(B)/4k/imports.inc: src/4k/imports.txt tools/imports.py | $(B)/4k
	$(PY) tools/imports.py $< $@

$(B)/4k/payload.o: src/4k/host.s $(B)/4k/imports.inc $(B)/4k/common.min $(B)/4k/sim.min $(B)/4k/view.min
	as --64 -I $(B)/4k $< -o $@

# ------------------------------------------------------- 16k/64k: C host ----
define C_DEMO
$(B)/$(1)/imports.h: src/$(1)/imports.txt tools/imports.py | $(B)/$(1)
	$$(PY) tools/imports.py $$< $$@

$(B)/$(1)/shaders.h: $$(wildcard src/$(1)/*.glsl src/$(1)/*.comp src/$(1)/*.frag src/$(1)/*.vert) \
    tools/shaders.py tools/glslmin.py | $(B)/$(1)
	$$(PY) tools/shaders.py -m $$@ $$(foreach s,$$(SHADERS_$(1)),SH_$$(shell echo $$(s) | tr a-z A-Z)=$$(wildcard src/$(1)/$$(s).*))

$(B)/$(1)/payload.o: src/$(1)/main.c $(B)/$(1)/imports.h $(B)/$(1)/shaders.h src/common/rt.h src/common/api.h
	$$(CC) $$(PAYLOAD_CFLAGS) -Isrc/common -I$(B)/$(1) -c $$< -o $$@
endef
$(foreach d,16k 64k,$(eval $(call C_DEMO,$(d))))

# ------------------------------------------------------ compress and wrap ----
# The executable is assembled under build/ and only copied into place, padded to
# its exact size, if it fits.
define WRAP
$(B)/$(1)/payload.bin: $(B)/$(1)/payload.o src/loader/payload.ld
	ld -static --no-warn-rwx-segments -T src/loader/payload.ld --defsym=PAYLOAD_ADDR=0x500000 --gc-sections \
	    -o $(B)/$(1)/payload.elf $$<
	objcopy -O binary $(B)/$(1)/payload.elf $$@

$(B)/$(1)/packed.bin $(B)/$(1)/params.inc $(B)/$(1)/masks.bin &: $(B)/$(1)/payload.bin $(B)/tools/pack
	$(B)/tools/pack $$< $(B)/$(1)/packed.bin $(B)/$(1)/params.inc $(B)/$(1)/masks.bin

$(B)/$(1)/demo: $(B)/$(1)/packed.bin $(B)/$(1)/params.inc $(B)/$(1)/masks.bin src/loader/stub.s src/loader/stub.ld
	as --64 --defsym DUMP=0 -I $(B)/$(1) src/loader/stub.s -o $(B)/$(1)/stub.o
	ld -T src/loader/stub.ld --oformat binary $(B)/$(1)/stub.o -o $$@

morphdemo-$(1): $(B)/$(1)/demo
	@n=$$$$(stat -c %s $$<); echo "$$@: $$$$n bytes, padded to $$(SIZE_$(1))"; test $$$$n -le $$(SIZE_$(1))
	cp $$< $$@
	truncate -s $$(SIZE_$(1)) $$@
	chmod +x $$@

check-$(1): $(B)/$(1)/payload.bin $(B)/$(1)/packed.bin
	as --64 --defsym DUMP=1 -I $(B)/$(1) src/loader/stub.s -o $(B)/$(1)/stub_dump.o
	ld -T src/loader/stub.ld --oformat binary $(B)/$(1)/stub_dump.o -o $(B)/$(1)/stub_dump
	chmod +x $(B)/$(1)/stub_dump
	$(B)/$(1)/stub_dump | cmp - $(B)/$(1)/payload.bin && echo "$(1): round trip OK"
endef
$(foreach d,$(DEMOS),$(eval $(call WRAP,$(d))))

check: $(DEMOS:%=check-%)

clean:
	rm -rf -- build morphdemo-4k morphdemo-16k morphdemo-64k

.PHONY: all check clean $(DEMOS:%=check-%)
.DELETE_ON_ERROR:

# development: an unpacked build of a C host (see tools/devmain.c)
dev-%: $(B)/%/payload.o tools/devmain.c
	mkdir -p $(B)/dev
	NIX_DONT_SET_RPATH=1 $(CC) -no-pie -O1 $^ -o $(B)/dev/$* -ldl -Wl,--dynamic-linker=/lib64/ld-linux-x86-64.so.2
