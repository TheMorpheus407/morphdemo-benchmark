.PHONY: all sixtyfour sixteen four check-sizes clean

all: check-sizes

sixtyfour:
	bash sixtyfour/build.sh

sixteen:
	$(MAKE) -C sixteen

four:
	$(MAKE) -C four

check-sizes: sixtyfour sixteen four
	@test "$$(stat -c %s morphdemo-64k)" -eq 65536
	@test "$$(stat -c %s morphdemo-16k)" -eq 16384
	@test "$$(stat -c %s morphdemo-4k)" -eq 4096
	@wc -c morphdemo-64k morphdemo-16k morphdemo-4k

clean:
	$(MAKE) -C sixteen clean
	$(MAKE) -C four clean
	rm -rf sixtyfour/build
	rm -f morphdemo-64k morphdemo-16k morphdemo-4k
