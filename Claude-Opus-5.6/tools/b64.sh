#!/usr/bin/env bash
# build of the 64k.  DEV=1 adds shader error output
cd "$(dirname "$0")/.." && S=src/64k; tools/build_c.sh 64k ${SIZE:-65536} $S/main.c $S/imports.txt "common=$S/common.glsl sim=$S/sim.comp.glsl splat=$S/splat.comp.glsl vol=$S/vol.comp.glsl quadv=$S/quad.vert.glsl res=$S/res.frag.glsl bokv=$S/bokeh.vert.glsl bokf=$S/bokeh.frag.glsl post=$S/post.frag.glsl synth=$S/synth.glsl" -c $S/pack.cfg -t 24 -n 16 -L "$@"
