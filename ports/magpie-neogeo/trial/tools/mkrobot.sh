#!/bin/zsh
# tools/mkrobot.sh [DICT]: common/'s robot from snap/ into build/robotDICT.o, and tools/ngDICT with it
cd "$(dirname $0)/../snap/common"; L=${1:-CSW24}; O=../../build/rob$L; mkdir -p $O
python3 -I ../../engine/tools/patch.py engine.c $O/engine68.c; sed 's/wkmem = rdf(w); }/wkmem = rdf(w); robopen(lex); }/' tools/robot.c > $O/robot.c; grep -q 'robopen(lex)' $O/robot.c || exit 1
for f in $O/robot.c $O/engine68.c ../../engine/src/open68.c ../../test/robopen.c nerf.c sim.c game.c review.c; do clang -O2 -w -DHOST -DDICT_$L -I../../engine/src -I. -Itools -Wno-implicit-function-declaration -c -o $O/$(basename $f .c).o $f || exit 1; done
ld -r -arch arm64 -exported_symbol _robot_run -exported_symbol _robot_wrote -o ../../build/robot$L.o $O/{robot,engine68,open68,robopen,nerf,sim,game,review}.o
