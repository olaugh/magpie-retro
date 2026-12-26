#!/bin/sh
# test/build.sh B: Hatari with this directory's robot in it (the objects of tools/robot/build.sh, linked again), and the referee
set -e
H=$(cd "$(dirname "$0")" && pwd); B=$1; T=$(cd $H/../../../tools-dl/m68k-tools/hatari-build && pwd); S=$T/../hatari/src
mkdir -p $B/test; cc -std=gnu11 -O2 -w -I$H/../../tools/robot -c $H/robot.c -o $B/test/robot.o
cd $T; L=$(ninja -t commands src/hatari | tail -1 | sed -e 's/^: && //' -e 's/ && :$//' -e "s|src/CMakeFiles/Core.dir/robot.c.o|$B/test/robot.o|" -e "s| -o src/hatari | -o $B/test/hatari |"); eval "$L"; ls -la $B/test/hatari
C=${COMMON:-$H/../../../common}; E=$H/../../engine2; case $C in /*) ;; *) C=$H/../../../common;; esac
for l in NWL23 CSW24; do F="-O2 -DHOST -DFIRST=10 -w -DDICT_$l -I$C -I$E/src $H/referee.c $E/build/$l/engine68.c $C/game.c $C/nerf.c $C/sim.c $C/review.c"; cc -DLEAVESX -o $B/test/referee_$l $F; cc -o $B/test/referee_${l}_x $F; done; ls $B/test
