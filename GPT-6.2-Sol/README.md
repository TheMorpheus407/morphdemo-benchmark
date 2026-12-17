# MorphDemo

Three original audiovisual pieces on the theme **From Noise to Order**. Each opens fullscreen, runs for 60 seconds, and exits early on Escape.

## Build

Build all three from this directory on the supplied NixOS system.

```sh
make -j3
```

The build uses Bash, GNU Make, GCC, GNU ld, Python 3, and patchelf. The 64K build finds the installed SDL2 and OpenGL development headers in the Nix store. The programs use the supplied system loader, SDL2, and OpenGL. All shaders and score instructions are embedded at build time.

## Productions

| Executable | Exact bytes | Production |
| --- | ---: | --- |
| `morphdemo-64k` | 65,536 | **Faultline**. A field of restless stone settles into terraces and then a gateway at sunrise. A 120 BPM synth score drives the waves through the terrain. The native ELF contains the rendering and synthesis code directly. |
| `morphdemo-16k` | 16,384 | **Heliogram**. Dust gathers into segmented ribbons and resolves into a calibrated orbital instrument. A stereo synth and the animation share a 120 BPM timeline. The native ELF inflates its embedded production into an anonymous memory file and executes it in the same process. |
| `morphdemo-4k` | 4,096 | **Heliotaxis**. Copper fragments condense into lit rings and a split form gathers into the MORPH title. An embedded range and LZ decoder unpacks the native production directly into memory. Animation follows the synthesized stereo score's sample clock. |
