# MorphDemo — "From Noise to Order"

Three standalone real-time audiovisual demos. Each runs for 60 seconds, then exits
by itself (Escape quits early), renders procedurally in an OpenGL fragment shader,
and synthesizes its own music in an SDL audio callback.

## Build

On the supplied machine (NixOS, nix-ld):

```sh
cd /home/candidate/workspace
./build.sh
```

or equivalently `make`. This produces exactly:

```
morphdemo-64k  65536 bytes
morphdemo-16k  16384 bytes
morphdemo-4k    4096 bytes
```

`build.sh` links against the system libraries resolved by nix-ld by soname
(SDL2, OpenGL, libm, and liblzma for the 4K decompressor). No extra runtime
dependencies are shipped.

### Run

```sh
./morphdemo-64k
./morphdemo-16k
./morphdemo-4k
```

## Implementation

* **src/demo.c** — the 64K and 16K productions (`-DVARIANT=0/1`). One fullscreen
  triangle, a single GLSL 4.10 fragment shader, and a small synthesizer in the
  audio callback. A 5x7 bitmap font drawn in the shader spells MORPH. The two
  variants use different palettes, symmetries and musical colours.
* **src/mini.c** — the 4K production: a compact re-implementation of the same
  idea (noise field → radial lattice → radiant bloom, with MORPH in the final
  phase). Audio and visuals share a 120 BPM beat envelope so kicks, hats and
  the visual pulse stay locked together.
* **src/stub.c**, **src/stub.S**, **src/stub.ld** — the 4K packer stub. It is a
  tiny static ELF using only raw syscalls plus `lzma_stream_buffer_decode` from
  the system liblzma. At startup it inflates the embedded xz-compressed inner
  ELF into an anonymous buffer, writes it to a `memfd`, and execs that in-memory
  file. No external unpacker, shell, or file is involved.
* **src/start.c** — custom `_start` avoiding CRT startup overhead.
* **tools/snap.c**, **tools/snapwin.c** — optional X11 frame-grab utilities used
  for local verification; they are not part of any demo.

The three phases are cross-faded from a single time uniform:
emergence (0–21 s), transformation (13–45 s) and resolution (37–60 s), with
"MORPH" appearing briefly at the start and fully in the climax. The audio
arrangement follows the same boundaries: filtered noise and sparse tones, then
kick/snare/hat and bass, then arpeggio and pad.
