# MorphDemo - builds morphdemo-64k, morphdemo-16k and morphdemo-4k at their exact sizes.
# Needs only: GNU make, bash, gcc + binutils, python3 (standard library).  No headers or libraries of the demos'
# runtime dependencies are required.
export NIX_HARDENING_ENABLE :=
OPT ?=
OUT  = morphdemo-64k morphdemo-16k morphdemo-4k
TOOLS = tools/glslmin.py tools/embed.py tools/imports.py tools/mkexe.py tools/build_c.sh src/common/stub.S src/common/start.S src/common/payload.ld src/common/stub.ld

all: $(OUT)
	@stat -c '%8s bytes  %n' $(OUT)

build/pack: tools/pack.c
	@mkdir -p build
	gcc -O3 -msse4.2 -fopenmp -w $< -o $@ -lm

morphdemo-64k: build/pack $(TOOLS) tools/b64.sh $(wildcard src/64k/*)
	tools/b64.sh $(OPT)
	install -m755 build/64k/64k $@

morphdemo-16k: build/pack $(TOOLS) tools/b16.sh $(wildcard src/16k/*)
	tools/b16.sh $(OPT)
	install -m755 build/16k/16k $@

morphdemo-4k: build/pack tools/glslmin.py tools/imports.py tools/mk4.py tools/build4.sh src/common/payload.ld src/common/stub.ld $(wildcard src/4k/*)
	tools/build4.sh $(OPT)
	install -m755 build/4k/morphdemo-4k $@

# repeat the search for the best compression parameters (stored in src/*/pack.cfg)
optimise:
	$(MAKE) -B OPT=-O all

# development / test helpers, not needed for building
HARNESS = build/fakesdl.so build/livestat.so build/view build/synthrun
harness: $(HARNESS)
build/%.so: tools/%.c
	@mkdir -p build
	gcc -O2 -shared -fPIC -w $< -o $@
build/view build/synthrun: build/%: tools/%.c
	@mkdir -p build
	gcc -O1 -w $< -o $@ -L/run/current-system/sw/share/nix-ld/lib -lSDL2 -lGL -Wl,--dynamic-linker=/lib64/ld-linux-x86-64.so.2 -Wl,--allow-shlib-undefined

verify: all
	@mkdir -p build
	python3 tools/verify.py

clean:
	rm -rf build $(OUT)
.PHONY: all optimise harness verify clean
