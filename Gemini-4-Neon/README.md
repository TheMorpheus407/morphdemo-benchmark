# MorphDemo — FROM NOISE TO ORDER

Three self-contained Linux x86-64 realtime audiovisual demos sharing the theme **FROM NOISE TO ORDER** (*Emergence → Transformation → Resolution*), each with a distinct visual architecture, procedural audio engine, and exact binary size.

| Executable | Exact Size | Title | Runtime | Visual Pipeline | Audio Engine |
| :--- | ---: | :--- | ---: | :--- | :--- |
| `./morphdemo-4k` | **4,096 B** | *STATIC MONOLITH* | 58.0 s | Single unified OpenGL 4.5 GLSL shader: 4-phase 3D raymarched KIFS brutalist tunnel, live GPU oscilloscope, beveled gold **MORPH**, mirror sea | Full 58 s 48 kHz stereo soundtrack synthesized on the GPU into an `RG32F` FBO (`2048×1360`), queued via `SDL_QueueAudio` |
| `./morphdemo-16k` | **16,384 B** | *CHLADNI FLORA* | 60.0 s | 5-pass OpenGL 4.5 Core pipeline: live 512×512 ping-pong GPU Gray-Scott reaction-diffusion + Chladni standing-wave PDE terrain, bioluminescent glass helices, pearl liquid-crystal **MORPH**, 2-stage Kawase HDR bloom + ACES post | 7-instrument realtime CPU synthesizer (`synth.h`, 110 BPM, A minor → F major → A major) with stereo Schroeder reverb + 100 Hz 4-stem envelope sync |
| `./morphdemo-64k` | **65,536 B** | *ARCHITECT OF ENTROPY* | 62.0 s | 7-pass OpenGL 4.5 Core Compute + MRT pipeline: 262,144 GPU compute particles (`12 MiB` SSBO) depth-occluded against 5-act volumetric raymarching (volcanic canyon, fractal titanium cathedral, forged gold **MORPH** + eclipsing solar ring, mirror obsidian sea, Saturn harmonic orbital rings), radial god-rays, anamorphic lens flares, 3-tier Dual-Kawase HDR bloom + ACES post | 9-instrument realtime symphonic synthesizer (`synth.h`, 126 BPM, D minor → D major) with 4-line Hadamard FDN concert-hall reverb, dotted-eighth stereo ping-pong delay, and 100 Hz 8-stem sync telemetry |

## Build Instructions

All three executables rebuild cleanly from source using the pre-installed toolchain (`gcc`, `as`, `ld`, `objcopy`, `patchelf`, `strip`, `python3`, `make`) with zero `-dev` header packages required (`src/common/mini_sdl_gl.h` provides the x86-64 Linux SDL2/OpenGL ABI declarations):

```bash
# Build all three exact-size executables
make

# Clean and rebuild from scratch
make clean && make

# Build individual targets
make morphdemo-4k
make morphdemo-16k
make morphdemo-64k

# Compile-check all 14 GLSL shaders directly on the OpenGL 4.5 driver
make check-shaders
```

## Running

```bash
./morphdemo-4k
./morphdemo-16k
./morphdemo-64k
```

Each executable opens a fullscreen OpenGL window, plays synchronized realtime visuals and audio for 58–62 seconds, exits cleanly when finished, and terminates immediately on **Escape** or window close.

## Implementation Overview

- **Self-Extracting Packer (`src/packer/stub.S`, `src/packer/stub_4k.S`, `tools/pack_lzma.py`)**: Each executable consists of a hand-crafted 120-byte ELF64 header, a pure x86-64 assembly LZMA1 decompressor (`stub_4k.bin` 928 B with `lc=0`, `stub.bin` 1,082 B with configurable `lc`), raw LZMA1 stream metadata, and zero-padding to the exact power-of-two target size. At launch, the stub decompresses the stripped inner ELF into anonymous memory via raw Linux syscalls (`mmap`, `memfd_create`, `write`) and transfers control directly with `execveat(AT_EMPTY_PATH)` — zero external unpackers, shells, subprocesses, or filesystem accesses.
- **Zero-RPATH Dynamic Linking**: Inner ELFs are compiled with `-nostdlib -no-pie -fno-pie -fno-plt`, a minimal `_start` stack-alignment trampoline, `/lib64/ld-linux-x86-64.so.2` (`nix-ld`), zero `RPATH`/`RUNPATH`, and link exclusively against `libSDL2-2.0.so.0`, `libGL.so.1`, and `libm.so.6`.
- **Shader Pipeline (`tools/minify_glsl.py`)**: Minifies GLSL sources into embedded C string headers at build time while preserving full human-readable shader files under `src/demo4k/`, `src/demo16k/`, and `src/demo64k/`.
