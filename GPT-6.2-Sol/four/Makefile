BUILD := .build
export TMPDIR := $(abspath $(BUILD))
CFLAGS := -Os -ffreestanding -fPIC -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-strict-aliasing

.PHONY: all clean
all: ../morphdemo-4k

$(BUILD):
	mkdir -p $@

$(BUILD)/shader.inc: heliotaxis.frag minify.py | $(BUILD)
	python3 minify.py $< > $@

$(BUILD)/payload.o: demo.c $(BUILD)/shader.inc
	gcc $(CFLAGS) -I $(BUILD) -c $< -o $@

$(BUILD)/payload: $(BUILD)/payload.o payload.ld
	ld -nostdlib -T payload.ld --oformat=binary $< -o $@

../morphdemo-4k: $(BUILD)/payload pack.py unpack.c unpack.ld
	python3 pack.py $< $@

clean:
	rm -rf $(BUILD)
