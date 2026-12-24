#!/usr/bin/env bash
# build of the 16k.  DEV=1 adds shader error output
cd "$(dirname "$0")/.." && S=src/16k; tools/build_c.sh 16k ${SIZE:-16384} $S/main.c $S/imports.txt "common=$S/common.glsl pat=$S/pat.comp.glsl shardv=$S/shard.vert.glsl shardf=$S/shard.frag.glsl quadv=$S/quad.vert.glsl scene=$S/scene.frag.glsl post=$S/post.frag.glsl motev=$S/mote.vert.glsl motef=$S/mote.frag.glsl synth=$S/synth.glsl" -c $S/pack.cfg -t 24 -n 16 -L "$@"
