#!/bin/zsh
# CLOCK=1: 5 minutes a side instead, 2: 10. long.sh THINK SAMPLES SEED..: games with 25 minutes a side (odd seeds; 5, 15, 25.. are full strength), the person taking THINK seconds a turn, and a simulation
# of SAMPLES samples afterwards, on every console. Every play and the simulation are checked
cd "$(dirname "$0")/.."; export THINK=$1 SAMPLES=$2; shift 2; L=(build/NWL23.gen.lex build/NWL23.gen.lvs)
one() { local t=$SECONDS n="$1"; shift; "$@" 2>&1 | grep -v "^game" | sed "s/^/$n: /"; echo "$n: took $((SECONDS-t)) s here"; }
for s in $@; do one "genesis $s" tools/gx ../magpie-retro/play/build/magpie.bin f $((60+s*7)) R build/md.sym $L 1 $s & one "snes $s" tools/snrobot.sh 1 $s & for m in cgb dmg; do one "$m $s" tools/gbrobot.sh $m 1 $s & done; done; wait
