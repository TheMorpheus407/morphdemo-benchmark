export TMPDIR := $(CURDIR)/.test
export XDG_CACHE_HOME := $(TMPDIR)
export __GL_SHADER_DISK_CACHE := 0

# Reserve r15 for the main thread's import table.  In play(), x87 keeps the
# oscillators completely local to the audio thread.
CFLAGS = -Oz -fno-stack-protector -fno-asynchronous-unwind-tables -fno-pie \
         -ffast-math -fno-plt -mfpmath=387 -ffixed-r15 -fomit-frame-pointer -I.test

.PHONY: all clean
all: ../morphdemo-4k

.test:
	mkdir -p $@

.test/shader.h: minify.py corona.frag | .test
	python3 minify.py > $@

.test/demo: show.c score.c .test/shader.h layout.py inner.ld Makefile
	gcc $(CFLAGS) -S -o .test/show.s show.c
	python3 layout.py > .test/intro.s
	as -o .test/intro.o .test/intro.s
	ld -T inner.ld -o $@ .test/intro.o

.test/pack: pack.c | .test
	gcc -O3 -o $@ $<

.test/run: .test/demo .test/pack boot.s boot.ld
	.test/pack < $< > .test/blob
	as --defsym COUNT=$$(wc -c < $<) -o .test/boot.o boot.s
	ld -T boot.ld -o $@ .test/boot.o

../morphdemo-4k: .test/run
	wc -c $<
	test "$$(wc -c < $<)" -le 4096
	cp $< $@
	truncate -s 4096 $@
	chmod 755 $@

clean:
	python3 -c "from pathlib import Path; import shutil; shutil.rmtree('.test',ignore_errors=True); Path('../morphdemo-4k').unlink(missing_ok=True)"
