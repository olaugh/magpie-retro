#!/bin/bash
# The word map's search against the graph's: host/wtest.sh [GAMES [SEED]], both lexicons
cd "$(dirname "$0")/.."; . ./env.sh; for D in ${DICT:-NWL23 CSW24}; do cc -O2 -w -DHOST -DMAXTOP=48 -DDICT_$D -DENGINE_C="\"$COMMON/engine.c\"" -I. -I$COMMON -o $P5W/wtest_$D host/wtest.c engine_p.c wmp.c $COMMON/game.c $COMMON/sim.c $COMMON/nerf.c || exit 1
  $P5W/wtest_$D $COMMON/build/$D.gen.lex $COMMON/build/$D.gen.lvs $COMMON/build/$D.wk $LEXICA/$D.wmp ${1:-60} ${2:-1} || rc=1; done; exit $rc
