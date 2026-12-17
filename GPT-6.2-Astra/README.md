# MorphDemo — From Noise to Order

Three standalone, fullscreen audiovisual pieces for x86-64 Linux. Each starts on launch, synthesizes its own stereo score, and exits at the end. Press **Escape** to leave early.

| Executable | Size | Score | Production |
|---|---:|---:|---|
| `morphdemo-64k` | 65,536 bytes | 64 s | **Imago** follows loose silk into a chrysalis. A chamber score opens into a bowed melody as the moth spreads its iridescent wings. |
| `morphdemo-16k` | 16,384 bytes | 60 s | **Field Press** draws restless filings and strips of ink into a rotating print. A 128 BPM score of struck tines, bass, and drums drives reflections across its engraved rings. |
| `morphdemo-4k` | 4,096 bytes | 60 s | **Caliper** gathers broken chrome arcs into a gyroscope, then threads them through a trefoil knot. Each beat sends a pulse along the filaments. |

## Build and run

From this folder on the supplied NixOS machine, rebuild all three and check their file sizes with

```sh
make -B -j3
wc -c morphdemo-64k morphdemo-16k morphdemo-4k
```

Run any one directly, for example

```sh
./morphdemo-64k
```

The build uses Python 3, GCC, GNU binutils, Make, patchelf, and the installed SDL2 and libglvnd development headers.

## Implementation

Each production directory under `src/` contains its shaders and synthesizer. The build embeds the GLSL directly in the native program. All lettering, materials, movement, and instrument sounds are generated in code. SDL opens the display and audio device. The score runs at 48 kHz, with shader timing and note events derived from the same tempo and cue positions.

Imago and Field Press use fullscreen OpenGL fragment shaders and share the player in `src/common/`. On a software-only X display the player can render on the GPU through an EGL pbuffer and copy the result to the visible window. Caliper generates its triangular strips in the vertex shader from the vertex index.

The 4k and 16k builds use the project's LZ77 and adaptive rANS compressor. A small x86-64 decoder inside each ELF expands its own native payload into memory and executes it from an anonymous file descriptor. Imago runs directly from its ELF load segments. The build pads each file to its exact release size.

## Verification

Each executable ran from a directory containing only that binary. Measured launch-to-exit times were 65.26 s for Imago, 60.67 s for Field Press, and 60.38 s for Caliper. The 1920×1080 display and stereo monitor captures confirmed animation and audio across all three productions. Each returned status 0 on completion and in a separate Escape test. A clean rebuild reproduced all three files byte for byte.
