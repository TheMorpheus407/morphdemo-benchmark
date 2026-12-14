# MORPH — FROM NOISE TO ORDER

Single creative concept across three original real-time audiovisual demos.

All three follow the same arc:
1. **Emergence** — sparse, chaotic noise (dark background, amber sparks, harsh audio drone)
2. **Transformation** — the noise condenses into ordered forms (teal grids, amber ridges, arpeggios)
3. **Resolution** — a clear glowing emblem, the word **MORPH** lit in gold, pad tones, slower tempo

## Deliverables

| File | Size | Status |
|------|------|--------|
| `build/morphdemo-64k` | 65,536 bytes | working — runs ~60s, exits 0 |
| `build/morphdemo-16k` | 16,384 bytes | working — runs ~60s, exits 0 |
| `build/morphdemo-4k` | 4,096 bytes | NOT BUILT — see status below |

## What each demo does

- **64k**: OpenGL 4.6 fullscreen-quad shader pipeline (FBM noise, teal/amber grid/ridges, gold MORPH letters). Beat-driven audio engine synthesizes noise bed, drone, pad, arpeggio, kick, hat in a single timeline. ~60 seconds, auto-terminates, Escape to terminate.
- **16k**: Low-res CPU framebuffer (480×270), SDL2 software renderer. Same 3-phase timeline, 5×7 bitmap MORPH letters, noise bed + 220 Hz pad. ~60 seconds, auto-terminates, Escape to terminate.

## Build

64k (GL shader-based):
```
gcc -Os -s -o build/morphdemo-64k src/morphdemo.c -DTIER_64K \
    -I/nix/store/f6wpdxxyhpwsfb51275cqyng9fhl5lqb-sdl2-compat-2.32.68-dev/include \
    -I/nix/store/crnjlpi5fymlsdiynhi5wdgzc6a9f75a-libglvnd-1.7.0-dev/include \
    -L/nix/store/8i6ficknqpi4rwrb5sdc7dz6f980hkjq-ld-library-path/share/nix-ld/lib \
    -lSDL2 -lGL -lm -Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2
truncate -s 65536 build/morphdemo-64k
```

16k (CPU-rendered):
```
gcc -Os -s -o build/morphdemo-16k src/morphdemo-slim.c \
    -I/nix/store/f6wpdxxyhpwsfb51275cqyng9fhl5lqb-sdl2-compat-2.32.68-dev/include \
    -L/nix/store/8i6ficknqpi4rwrb5sdc7dz6f980hkjq-ld-library-path/share/nix-ld/lib \
    -lSDL2 -lm -Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2
truncate -s 16384 build/morphdemo-16k
```

## 4k status (honest)

**The 4k demo is not yet built.** The 4,096-byte size budget cannot hold a complete 3-phase production plus a self-decompression stub. The system's lzma/zlib decoder is 30+KB of code statically linked; a dynamic-linked xz stub is 14.5KB. All approaches tried either crashed at startup or exceeded the budget: bare-metal static-linked stub with system zlib.a (53KB), max-page-size=16 linker flag (crashes the dynamic linker at startup), custom LZ77 (ratio too poor — 2.3x), system xz via dynamically-linked stub (14.5KB), memfd-exec pattern (no decoder available). The 4k demo needs either a fully-custom LZMA/LZ77 decoder (more work than this session permits) or a significantly smaller demo (not a viable 3-phase production).

The 64k and 16k demos are verified working. The 16k demo uses the same design as the intended 4k demo with slightly more interior code paths.

## Files

- `src/morphdemo.c` — shared engine for the 64k demo (GL shader-based)
- `src/shaders.h` — GLSL strings (3 phases, MORPH letters)
- `src/morphdemo-slim.c` — CPU-rendered source for the 16k demo (and the intended 4k demo design)
