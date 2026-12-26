#!/bin/zsh
# shots.sh: pictures/ from the demo ROMs: NAME = machine, layout, position, colors
cd "$(dirname "$0")"; T=${TMPDIR:-/tmp}/magpie-sms.$$; mkdir -p $T
one() { t=$1; e=$2; g=(); [[ $t == gg ]] && g=(-gg); a=(f 3000); i=0; n=(1 2 3); [[ $t == gg ]] && n=(1 2); for L in $n; do for c in dark light; do for p in 1 2 3; do a+=(s $T/$t-$L-$p-$c.png b C000 14 k 1 3 f 3000); done; a+=(k R 3 f 3000); done; a+=(k 2 3 f 3000); done
build/$e build/demo/demo.$t $g $a; for f in $T/$t-*.png; do python3 -I tools/shape.py $f pictures/$(basename $f) $t; done; }
one sms ${EMU:-gpgx} & one gg ${EMU:-gpgx} & wait
