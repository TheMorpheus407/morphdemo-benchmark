# MorphDemo - FROM NOISE TO ORDER

Three self-contained real-time audiovisual demos for Linux x86-64 (OpenGL 4.6, SDL2), made as a trilogy: *wave*, *light*, *matter*.
Every picture and every sound is computed at run time; there are no assets of any kind.

| file | size | piece | length |
|---|---|---|---|
| `morphdemo-4k` | 4,096 bytes | **Wave** - one equation, six plane waves. With random wave vectors it is a cloud of debris in three clashing coloured lights; as the vectors align it crystallises into a lantern, a tunnel of ever more symmetric lattices, and finally the word in plain white light. Path traced. | 60 s |
| `morphdemo-16k` | 16,384 bytes | **Light** - splinters of glass drift through a dark nave. Bar by bar they fly to the wall and become a rose window whose light writes on the floor; it bursts once and re-forms as the word. | 60 s |
| `morphdemo-64k` | 65,536 bytes | **Matter** - television static turns out to be 16.7 million grains of sand. The wind takes them, sound arranges them on a vibrating plate (Chladni figures), lifts them into bodies, and leaves the word standing in a raked garden. (The word is in the picture from the first second: inside its strokes the opening static scrolls, outside it flickers, so at first it exists only in motion.) | 62 s |

Run them directly (`./morphdemo-4k`); they open fullscreen, play once and exit. **Escape** quits at any time.

## Building

    make            # builds all three executables into this directory (a few seconds)
    make verify     # optional: size, Escape, strace and full-length run checks on the current X display (about 2 minutes)

Needed: GNU make, bash, gcc with binutils, python3 (standard library only) - all part of the supplied environment. No
headers, import libraries or network access are needed. The build is reproducible. `make optimise` repeats the search for the
best compression parameters, whose results are stored in `src/*/pack.cfg`.

Individually: `make morphdemo-4k`, `make morphdemo-16k`, `make morphdemo-64k`.

## How it works

**Executable format** (`src/common`, `src/4k/stub4.S`, `tools/pack.c`). Each file is a hand-made dynamic ELF: header, a small
depacker and one compressed block. The depacker is a context-mixing decompressor in x87 assembly (up to 16 contexts, log-odds
mixing with online-trained weights, 32-bit arithmetic decoder); it unpacks into memory and jumps there. No external unpacker, no
temporary files, no child process. The unpacked program finds its SDL2 and OpenGL functions by CRC-32C hash through the
dynamic linker's `link_map`. In the 4k, header and depacker together take 635 bytes (two header fields double as constants of
the model, and the zero bytes behind the end of the file terminate the dynamic section). Remaining bytes up to the exact size are
zero padding.

**Shaders** are minified by `tools/glslmin.py` (scope-aware renaming across a whole program set). **Sound** is synthesised by
a compute shader in three passes: dry mix, diffusion, velvet-noise reverb and master. Timing in picture and sound comes from
the same bar counter, and several events (the 4k's random clicks, the 16k's glass pings) are the same function evaluated in both.

* **4k** `src/4k`: assembly host, one synth shader, one path tracer in a compute shader (12 samples per pixel, next-event
  estimation, depth of field, bloom from the frame history, which shares its buffer with the soundtrack), one tiny display shader.
* **16k** `src/16k`: a compute shader draws the window pattern and numbers its panes; 2,048 panes are instanced both into a
  four-layer coloured light map (as seen by the sun) and into the picture; the nave is ray marched with volumetric light. Rendered
  internally at up to 3840x2160.
* **64k** `src/64k`: 16.7 million grains are simulated and splatted by compute shaders, with shadow map, voxel
  occlusion and light volume, mirror reflections, depth of field and temporal reprojection.

Reference hardware is the RTX 5090 at 60 fps. All three measure their frame time and fall back to coarser blocks (4k), lower internal
resolution (16k) or fewer grains (64k) when a frame takes too long, so they stay in sync with the music even on a software renderer.
Timing follows the wall clock, never the frame count: total run time including start-up is 61-66 s.

`tools/fakesdl.c`, `livestat.c`, `kwin.sh`, `stems.py`, `audio.py`, ... are the development harness (headless capture, timing, audio
analysis). They are not used by the build.
