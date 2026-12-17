# MORPH — From Noise to Order

Three independent x86-64 Linux demos for the supplied NixOS machine. Each renders at 1920 × 1080, synthesizes its own stereo score, and exits automatically. Press **Escape** to leave early.

| Executable | Bytes | Score | Piece |
| --- | ---: | ---: | --- |
| `morphdemo-64k` | 65,536 | 60 s | **The Wind Remembers** · Ink spreads into a mountain landscape. A murmuration circles an eclipse and cranes fly into daylight. |
| `morphdemo-16k` | 16,384 | 60 s | **The Dynamo** · Drifting metal assembles around a hot core. A flight through the spinning machinery ends at a closing iris. |
| `morphdemo-4k` | 4,096 | 64 s | **Corona** · A turbulent luminous cloud condenses into a braid, a vortex and a crystalline rosette. |

## Build and run

From this directory, using the supplied GNU Make, GCC, binutils, Python 3 and coreutils, run

```sh
make clean
make -j4
wc -c morphdemo-64k morphdemo-16k morphdemo-4k
```

Launch any one directly. Allow a few seconds for initialization.

```sh
./morphdemo-64k
./morphdemo-16k
./morphdemo-4k
```

## Implementation

- `grand/` combines procedural brush geometry, layered GLSL washes, water reflections, flock trajectories and articulated feathered wings. Plucked strings, winds, drums, bowed strings and bells share a 128 BPM timeline with the painting.
- `medium/` uses signed distance fields, material shading, depth of field and bloom. The 128 BPM electronic arrangement drives the piston motion, lights and camera cuts.
- `tiny/` uses a folded volumetric field and analytic lettering. A 120 BPM FM synthesizer with stereo feedback generates audio in blocks.
- `common/` contains the larger demos’ player and compression code. All three use OpenGL on a directly selected EGL device, SDL2 for presentation and input, and the PulseAudio simple API for playback. The animation tracks the audio cursor with latency compensation.

The build embeds the shaders and compresses each native program with a binary range coder. Each ELF contains its own decoder, which expands the program into an anonymous memory file and executes it in the same process. Padding brings the files to their exact sizes. Only the system runtime libraries are needed to play them.
