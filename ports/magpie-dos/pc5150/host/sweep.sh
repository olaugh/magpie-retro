#!/bin/bash
# host/sweep.sh WORK POSITIONS GAMES: levels kept and room for them, against arcs read
W=$1; P=$(cd "$(dirname "$0")/.." && pwd); S=/private/tmp/claude-501/dossnap/common; shift
for a in "7 60000" "7 6000" "5 6000" "4 6000" "3 6000" "0 6000" "7 3000" "7 1000"; do set -- $1 $2 $a; $P/host/build.sh $W $S -DLEVELS=$3 -DPRES=${4}u; echo "== levels $3 entries $4"; $W/pos86 check $W/NWL23.15.dwg $S/build/NWL23.gen.lvs 0 $2 $W/$1; done
