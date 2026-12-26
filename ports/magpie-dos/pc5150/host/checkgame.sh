#!/bin/bash
# host/checkgame.sh TABLES OUTDIR: builds check86 (host/check86.c) and prints the command to use it. TABLES: where host/check.sh put NWL23.pdw .lv8 .txt and CSW24's
P=$(cd "$(dirname "$0")/.." && pwd); T=$1; O=$2; C=${COMMON:-$P/../../common}; D="-DDICT_BOTH -DDAWG -DPACKED -DLEAVES4 -DTABLE8 -DONLYSMALL -DMAXTOP=16 -DARMS=6 -DNBEST=5 -DENDREVIEW=24 -DENDDEEP=100 -DTWOBLANK=12 -DSIMBLANKS=4"
cc -O2 -DHOST -w $D -I$P/../shared -I$P/host -I$P/src -I$C -DREVIEW_C="\"$C/review.c\"" -DGAME_C="\"$C/game.c\"" ${X} -o $O/check86 $P/host/check86.c $P/src/{load86,engine86,review86,game86}.c $P/../shared/sim.c || exit 1
echo "$O/check86 $T/NWL23.pdw $T/NWL23.lv8 $T/NWL23.txt $T/CSW24.pdw $T/CSW24.lv8 $T/CSW24.txt \"\$@\"" > $O/check86.sh
