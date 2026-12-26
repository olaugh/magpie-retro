#!/bin/sh
# test/build.sh: $B/refNWL23 and $B/refCSW24, the referee with vAmiga in it. FROZEN=1: with common/'s own engine and ref...all with the 68000 version's (both for a machine with all the leaves)
set -e; cd "$(dirname "$0")/.."; COMMON=${COMMON:-$PWD/common}; B=${B:-/private/tmp/claude-501/m68k/am}; O=$B/ref; mkdir -p $O; S=../../tools-dl/m68k-src; E=../engine2
F=$(ninja -C $S/vamiga-build -t commands VAHeadless | grep Headless.cpp.o | tr ' ' '\n' | grep -E '^-(I|D)')
c++ -std=c++20 -O2 -fno-access-control -w $F -Itest -I../tools/robot -c test/hw.cpp -o $O/hw.o
sed 's/^int rh_dummy.*//' ../tools/robot/robot.c > $O/png.c; cc -std=gnu11 -O2 -w -Drobot_stepping=robot_stepping_ -I../tools/robot -c $O/png.c -o $O/png.o
for L in NWL23 CSW24; do for K in 68 ${FROZEN:+fz all}; do
  if [ $K = 68 ]; then D="-DHOST -DCLOCKS -DLEAVESX -I$E/src"; G=$B/engine68.c; elif [ $K = all ]; then D="-DHOST -DCLOCKS -DALL -I$E/src"; G=$B/engine68.c; else D="-DHOST -DCLOCKS -DFROZEN -I$COMMON/host"; G=$COMMON/engine.c; fi
  X=""; for f in test/play.c test/host.c $G $COMMON/game.c $COMMON/nerf.c $COMMON/sim.c $B/review68.c; do o=$O/$L$K-$(basename $f .c).o; cc -O2 -w $D -DDICT_$L -I$COMMON -Itest -I../tools/robot -c $f -o $o; X="$X $o"; done
  c++ -o $B/ref$L$( [ $K = 68 ] || echo $K) $X $O/hw.o $O/png.o $(find $S/vamiga-build -name '*.a') $(find $S/vamiga-build -name '*.a') -lz -framework CoreMIDI -framework CoreFoundation
done; done; ls $B/ref?*
