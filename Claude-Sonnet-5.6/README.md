# MORPH: three size-limited demos on "From Noise to Order"

Native x86-64 Linux, real-time OpenGL compute graphics, synthesised music,
no assets of any kind.

| file            | bytes on disk | runs   | title      |
|-----------------|--------------:|-------:|------------|
| `morphdemo-4k`  |          4096 | 62.0 s | MYCELIA    |
| `morphdemo-16k` |         16384 | 61.3 s | ANNEAL     |
| `morphdemo-64k` |         65536 | 63.0 s | COSMOGONY  |

## Build and run

```sh
make          # builds morphdemo-4k, morphdemo-16k, morphdemo-64k here
make check    # checks that each loader reproduces its payload bit for bit
make clean    # removes build/ and the three executables

./morphdemo-4k        # Escape quits; otherwise each demo ends by itself
./morphdemo-16k
./morphdemo-64k
```

Building needs gcc, GNU binutils, make and Python 3.  Running needs an x86-64
CPU with AVX-512 (BW, DQ, VL) and FMA, an OpenGL 4.5 GPU and the system SDL2
(developed on an RTX 5090 through XWayland).  On the very first run the driver
compiles the shaders, leaving the window black for up to about 4 s.

## How it fits

* **Loader** (`src/loader/stub.s`): a hand-made ELF64 whose program headers
  and dynamic table overlap the ELF header.  It declares one dependency,
  `libSDL2-2.0.so.0`.  At start it unpacks the program into memory.
* **Packer** (`src/loader/pack.c`): context mixing (14 byte-context models,
  a small online-trained mixer).  It searches the model set for each demo.
* **Imports** (`src/common/rt.h`, `tools/imports.py`): functions are found by
  walking the dynamic linker's library list and matching 4-byte GNU hashes.
* **Shaders** are minified at build time (`tools/glslmin.py`) and compiled by
  the driver.

Packed, the programs take 4094, 9556 and 12921 bytes; the rest of each file
is zero padding up to the required size.

## The demos

**4k, MYCELIA** (`src/4k`, assembly host).  A slime-mould simulation with a
million agents on a 1920x1080 trail map: grain, then worm-like trails, then
three competing colour networks, a six-fold mandala, and finally the organism
is drawn onto a distance field of the letters and spells MORPH.  The 120 BPM
soundtrack comes from the same compute shader.

**16k, ANNEAL** (`src/16k`, C host).  Ray marching, told as the cooling of
matter: a molten crust gathers into a drop, is quenched, grows crystals, and
becomes a lattice that a wave of order snaps into place; then a ray-traced
brilliant-cut diamond, then MORPH in gold on a mirror floor.  96 BPM,
synthesised with its reverb on the GPU.

**64k, COSMOGONY** (`src/64k`, C host).  Eight million particles, each a
function of its number and the time, added into a light buffer with depth of
field, motion blur and bloom: television static implodes and bursts into a
cosmic web, then a galaxy, a ringed planet, a torus knot, DNA, a strange
attractor, a tree, a tesseract, a gravitationally lensed black hole that
collapses and bursts into solid glass-to-gold lettering, a mandala, and one
last point.
128 BPM, D minor resolving to D major; the score is synthesised on the GPU,
with a feedback-delay reverb and limiter on the CPU.

## Layout

`src/4k`, `src/16k`, `src/64k` hold the demos; `src/common` and `src/loader`
the runtime, packer and ELF stub.  In `tools`, `shaders.py`, `glslmin.py` and
`imports.py` are part of the build.  The rest are optional test helpers
(virtual desktop, frame and audio capture, real-time acceptance run).
