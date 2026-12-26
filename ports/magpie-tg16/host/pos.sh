#!/bin/zsh
# host/pos.sh [GAMES]: the C twin against common/'s engine on the Mac. pos: the same small leaves in both, so every equity must agree. desk: common/'s own leaves, what the small ones cost. Words of common/ are read from ../common/build
cd "$(dirname "$0")/.."; C=common; B=build; F=../common/build; N=${1:-300}
python3 -I tools/patch.py $C/engine.c $B/engine_n.c && python3 -I tools/small.py $C/engine.c $B/engine_small.c || exit 1
for D in ${=DICTS:-NWL23 CSW24}; do (W="-O2 -w -DHOST -DDICT_$D -Ihost -I$C -Isrc"; O="$C/game.c $C/nerf.c $C/sim.c"; P=${PRES:-1280}
 cc ${=W} -DFROZEN -o $B/frozen_$D host/pos.c host/stub.c $B/engine_small.c ${=O} && cc ${=W} -DTWIN -DPRES=$P -o $B/twin_$D host/pos.c host/stub.c $B/engine_n.c ${=O} || exit 1
 cc ${=W} -DTWIN -DFEW=20 -DPRES=$P -o $B/deskt_$D host/desk.c host/stub.c $B/engine_n.c ${=O} && cc ${=W} -o $B/desk_$D host/desk.c host/stub.c $C/engine.c ${=O} || exit 1
 $B/frozen_$D $F/$D.gen.lex $B/$D.lv8 $C/build/$D.wk 0 $((N/10)) $B/pos_$D && echo "$D, the same leaves:" && $B/twin_$D $B/$D.nw $B/$D.lv8 $C/build/$D.wk 0 $((N/10)) $B/pos_$D
 $B/deskt_$D $D $B/$D.nw $B/$D.lv8 $C/build/$D.wk 2000 $((2000+N)) $B/desk_$D.g && $B/desk_$D $D $F/$D.gen.lex $F/$D.gen.lvs $C/build/$D.wk 2000 $((2000+N)) $B/desk_$D.g) > $B/pos_$D.out 2>&1 & done; wait; cat $B/pos_{NWL23,CSW24}.out
