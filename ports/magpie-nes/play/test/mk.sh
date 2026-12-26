#!/bin/zsh
# test/mk.sh: build/robot_DICT, from common/, the twin and the emulator
cd "$(dirname "$0")/.."; C=${COMMON:-../../common}; E=../engine; B=build; python3 -I $E/tools/patch.py $C/engine.c $B/engine_n.c && python3 -I $E/tools/small.py $C/engine.c $B/engine_small.c && python3 -I $E/tools/simc.py $C/sim.c $B/sim_n.c || exit 1
for D in ${=DICTS:-NWL23 CSW24}; do W="-O2 -w -DHOST -DDICT_$D -DMAXTOP=16 -I$E/host -I$C -I$E/src"; O=$B/rb_$D; mkdir -p $O
 cc ${=W} -fno-common -fvisibility=hidden -c -o $O/second1.o test/second.c && ld -r -arch arm64 -exported_symbol _small_best -exported_symbol _small_check -o $O/second.o $O/second1.o || exit 1     # its other names do not show: there is a second engine beside it
 cc ${=W} -DTWIN -DPRES=1792 -DCLOCKS -o $B/robot_$D test/run.c test/robot.c test/twin.c $O/second.o $C/game.c $C/nerf.c $C/sim.c $C/review.c || exit 1; done
