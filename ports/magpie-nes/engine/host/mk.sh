#!/bin/zsh
# host/mk.sh: the programs that check the C twin (src/search_n.h) on the Mac, in build/
cd "$(dirname "$0")/.."; C=${COMMON:-../../common}; B=build; TABN=${TABN:-4}; export TABN; X="$X -DPRES=$((1024*TABN-256))"
python3 -I tools/patch.py $C/engine.c $B/engine_n.c && python3 -I tools/small.py $C/engine.c $B/engine_small.c || exit 1
for D in ${=DICTS:-NWL23 CSW24}; do W="-O2 -w -DHOST -DDICT_$D -Ihost -I$C -Isrc"
 cc ${=W} -DFROZEN -o $B/frozen_$D host/pos.c host/stub.c $B/engine_small.c $C/game.c $C/nerf.c $C/sim.c &&
 cc ${=W} ${=X} -DTWIN -o $B/twin_$D host/pos.c host/stub.c $B/engine_n.c $C/game.c $C/nerf.c $C/sim.c || exit 1; done
# the assembly beside the twin
test/mk.sh || exit 1
[ build/n5.o -nt tools/n5.c ] || { cc -O2 -w -c tools/n5.c -o build/n5.o && cc -O2 -w -DPROF -c tools/n5.c -o build/n5p.o; } || exit 1
for D in ${=DICTS:-NWL23 CSW24}; do W="$X -O2 -g -w -DHOST -DDICT_$D -DTWIN -Ihost -I$C -Isrc"; python3 tools/simc.py $C/sim.c $B/sim_n.c; cc ${=W} -DMAXTOP=16 -o $B/asm_$D host/asm.c host/stub.c $C/game.c $C/nerf.c $B/sim_n.c $B/n5.o && cc ${=W} -DMAXTOP=16 -DPROF -o $B/asmp_$D host/asm.c host/stub.c $C/game.c $C/nerf.c $B/sim_n.c $B/n5p.o || exit 1; done
# the whole engine as a ROM of its own
for D in ${=DICTS:-NWL23 CSW24}; do python3 tools/rom.py $D || exit 1; W="$X -O2 -g -w -DHOST -DDICT_$D -DTWIN -DMAXTOP=16 -DCLOCKS -Ihost -I$C -Isrc"; cc ${=W} -DPROF -o $B/rom_$D host/rom.c host/stub.c $C/game.c $C/nerf.c $C/sim.c $B/n5p.o || exit 1; done
