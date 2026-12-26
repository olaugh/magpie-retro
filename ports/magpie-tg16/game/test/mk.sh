#!/bin/zsh
# game/test/mk.sh: the robot for both dictionaries, build/robot_DICT and build/robotm_DICT for the owner's version
cd "$(dirname "$0")/../.."; B=build
cc -O2 -w -c tools/h6.c -o $B/h6r.o && python3 -I tools/patch.py common/engine.c $B/engine_n.c || exit 1
for D in ${=DICTS:-NWL23 CSW24}; do W="-O2 -g -w -DHOST -DDICT_$D -DTWIN -DFEW=20 -DPRES=1280 -DMAXTOP=16 -DARMS=6 -Igame/test -Igame -Ihost -Icommon -Isrc"
 for m in "" m; do (cc ${=W} ${m:+-DMINE} -o $B/robot${m}_$D game/test/robot.c game/view.c game/text.c game/judge.c game/game.c $B/engine_n.c common/nerf.c game/sim.c src/store.c $B/fonts1.c $B/fonts2.c $B/h6r.o) || exit 1; done; done
