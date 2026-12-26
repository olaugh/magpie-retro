#!/bin/sh
# tools/robot.o: the robot and an engine of its own, with only robot_run showing. DICT=CSW24: robotCSW24.o
T=robot; [ "${DICT:-NWL23}" = NWL23 ] || T=robot$DICT; D="-DDICT_${DICT:-NWL23}"
cd "$(dirname "$0")/.." && clang -O2 -w -DHOST $D -Ihost -c -o build/${T}1.o tools/robot.c && clang -O2 -w -DHOST $D -Ihost -c -o build/${T}2.o engine.c && clang -O2 -w -DHOST $D -Ihost -c -o build/${T}3.o nerf.c && clang -O2 -w -DHOST $D -Ihost -c -o build/${T}4.o sim.c && clang -O2 -w -DHOST $D -Ihost -c -o build/${T}5.o game.c && clang -O2 -w -DHOST $D -Ihost -c -o build/${T}6.o review.c && ld -r -arch arm64 -exported_symbol _robot_run -exported_symbol _robot_wrote -o tools/$T.o build/${T}1.o build/${T}2.o build/${T}3.o build/${T}4.o build/${T}5.o build/${T}6.o
