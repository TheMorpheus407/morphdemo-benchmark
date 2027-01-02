# MorphDemo — FROM NOISE TO ORDER

Three standalone native Linux audiovisual productions, each exactly one size
class, each a complete 60-second real-time show:

| executable | bytes | identity |
| --- | ---: | --- |
| `morphdemo-64k` | 65,536 | **Lumen Forge** — ember storm → astrolabe forge → solar rose |
| `morphdemo-16k` | 16,384 | **Aether Bloom** — turbulent aether → kaleidoscopic bloom → luminous lotus |
| `morphdemo-4k`  | 4,096  | **Signal Lattice** — particle noise → torus lattice → lotus mandala |

All visuals, audio, glyphs and music are generated at runtime by code inside
each executable. Nothing is read from the filesystem, no network is used, and
no external program is launched. Every production displays the word **MORPH**,
has three clearly distinguishable phases with continuous transitions, runs
for about 60 seconds and exits cleanly when finished or when Escape is pressed.

## Build

The build needs only tools already present in the supplied NixOS environment:
`gcc`, GNU `ld`, and `python3`. No extra packages, headers, or external assets
are required (the C sources declare their small SDL2/OpenGL ABI themselves and
link directly against the system libraries in
`/run/current-system/sw/share/nix-ld/lib`).

```sh
make
```

or, to rebuild all three from scratch:

```sh
make clean && make
```

The build writes the three final files into the repository root:
`morphdemo-64k`, `morphdemo-16k`, `morphdemo-4k`.

Build-time scripts:

- `tools/embed_shader.py` — minifies `src/shader_16k.frag` / `src/shader_64k.frag`
  and emits them as C string headers.
- `tools/pack_4k.py` — extracts the loadable payload of the inner 4k ELF and
  LZMA-compresses it (with the x86 BCJ filter) for the self-decompression stub.
- `tools/finalize_elf.py` — removes section headers, trims non-loaded bytes and
  pads each executable with zeros to its exact required size.

## Implementation

All three use SDL2 (window, OpenGL context, audio device, Escape/quit events)
and OpenGL, with no external fonts, textures, samples, or other assets. Audio
is synthesized at 48 kHz stereo inside the SDL audio callback; the callback's
sample clock also drives the animation clock so sound and picture stay in
step. Each show starts sparse/chaotic, builds structured geometry and harmony,
and resolves with the word MORPH before fading out and exiting after ~60 s.

### `morphdemo-64k` — Lumen Forge (65536 bytes)

Two-pass GLSL 1.20 pipeline: a 960×540 off-screen FBO renders the scene
(domain-warped furnace turbulence + rising embers → rotating 12-fold astrolabe
rings and star spokes → golden solar rose window), and a full-resolution
1920×1080 composite pass adds slight chromatic aberration, grain, vignette,
crisp SDF vector lettering **MORPH** with decorative rules, and the final fade.
The procedural score is at 108 BPM in E minor → G major (Em–C–G–D, resolving
G): filtered noise wind, fire crackle, drone, riser sweeps, kick, backbeat
snare, 16th hats, filtered saw bass, 16th pluck arpeggio, detuned saw pad and
a resolution lead melody, with stereo cross-delay. Shader kick pulses,
expanding beat rings and chord-driven color follow the same 108 BPM grid.

### `morphdemo-16k` — Aether Bloom (16384 bytes)

Single GLSL 1.20 fragment shader rendered to a 960×540 FBO and upscaled with
bilinear sampling: domain-warped fbm turbulence with sparkles and fbm plasma
→ 6/12-fold kaleidoscopic petals with concentric rings, core glow and beat
shockwaves → luminous cyan/gold lotus mandala with **MORPH** SDF lettering and
a dimmed central band. The procedural score is at 96 BPM in D minor
(Dm–Bb–F–C, resolving F major): breathing band-passed wind and crystal pings,
soft kick, filtered saw bass, 16th arpeggio, detuned sine pad, resolution bell
arpeggio and stereo delay. Visual beats/energy follow the same 96 BPM grid.

### `morphdemo-4k` — Signal Lattice (4096 bytes)

The smallest build holds a compact inner ELF (5,792-byte loadable payload:
fixed-function OpenGL + SDL2 demo, procedural audio, 3×5 dot-matrix font)
compressed with LZMA2 + x86 BCJ to 2,884 bytes. The outer 4,096-byte
executable is a native dynamically linked stub that decompresses its own
embedded inner ELF with system `liblzma` into an anonymous `memfd` and executes
it in place with `execveat` (self-decompression permitted by the brief; no
external unpacker, shell or program is invoked). The inner demo renders 1,024
additive points and a 32×32 lattice edge set (wireframe torus → 8-petal
mandala), plus large dot-matrix **MORPH** glyphs: phase I is a turbulent
web of particles/lines, phase II a rotating 3D torus wireframe, phase III the
mandala and text. Its 120 BPM A-minor synth uses noise/pings, pitch-dropping
kick, 16th sine arpeggio and chord pad (Am–F–C–G resolving C), with the kick
envelope driving geometric breathing, brightness and color pulses.

## Runtime notes

- Window: 1920×1080 borderless fullscreen desktop (SDL2 + OpenGL).
- Audio: 48 kHz stereo via SDL2/PipeWire (PulseAudio compatible).
- Duration: 60 s, automatically exits with status 0; Escape/close quits early.
- System libraries used at runtime (present in the supplied environment):
  `libSDL2-2.0.so.0`, `libGL.so.1`, `libm.so.6`; the 4k self-extracting
  launcher also uses `liblzma.so.5`.

## Verification

`make` produces the exact file sizes (verified with `stat -c %s`):

```
65536 morphdemo-64k
16384 morphdemo-16k
4096  morphdemo-4k
```

All three were run from start to finish on the supplied display/audio setup,
checked at multiple timestamps for the three phases and MORPH display, and
measured at ~60 s each. Escape was verified to terminate cleanly.
