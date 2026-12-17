.PHONY: all clean
all: morphdemo-64k morphdemo-16k morphdemo-4k

COMMON := tools/build.py src/four/pack.py $(wildcard src/common/*)
PACKER := src/four/unpack.S src/four/outer.ld

morphdemo-64k: $(COMMON) $(wildcard src/sixtyfour/*)
	python3 tools/build.py 64k

morphdemo-16k: $(COMMON) $(PACKER) $(wildcard src/sixteen/*)
	python3 tools/build.py 16k

morphdemo-4k: $(wildcard src/four/*)
	python3 src/four/build.py

clean:
	rm -rf build .build morphdemo-64k morphdemo-16k morphdemo-4k
