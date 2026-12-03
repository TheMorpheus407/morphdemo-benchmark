.PHONY: all clean verify
all:
	./build.sh
clean:
	rm -rf build morphdemo-64k morphdemo-16k morphdemo-4k
verify:
	@stat -c '%n %s' morphdemo-64k morphdemo-16k morphdemo-4k
