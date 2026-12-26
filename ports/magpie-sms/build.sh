#!/bin/zsh
# build.sh: the test ROM of whole turns, bench. DICT, FIRSTG, GAMES
export CONST=CODE   # constants beside the assembly, in bank 0: bank 1 is full
XF="-DCOUNTS -DFIRSTG=${FIRSTG:-0} -DGAMES=${GAMES:-2} $XF" PHASE="{extern void inphase(void); inphase();}" "$(dirname "$0")"/mk.sh ${NAME:-bench} "1:src/engine86.c 0:src/bench.c 0:../common/game.c"
