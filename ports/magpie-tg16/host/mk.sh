#!/bin/zsh
# host/mk.sh: the programs that hold the assembly beside its C twin (src/search_n.h), on the Mac, in build/. The twin was checked against common/'s engine by magpie-nes/engine and is so here by host/pos.sh
cd "$(dirname "$0")/.."; C=${COMMON:-common}; B=build; P=${PRES:-1280}
python3 -I tools/patch.py $C/engine.c $B/engine_n.c && python3 -I tools/simc.py $C/sim.c $B/sim_n.c || exit 1
PRES=$P test/mk.sh || exit 1
cc -O2 -w -c tools/h6.c -o $B/h6.o && cc -O2 -w -DPROF -c tools/h6.c -o $B/h6p.o && cc -O2 -w -o $B/hx tools/hx.c $B/h6.o && cc -O2 -w -o $B/tv tools/tv.c -lm || exit 1
for D in ${=DICTS:-NWL23 CSW24}; do W="-O2 -g -w -DHOST -DDICT_$D -DTWIN -DPRES=$P -DPRES6=$P -Ihost -I$C -Isrc -DMAXTOP=16"
 cc ${=W} -o $B/asm_$D host/asm.c host/stub.c $C/game.c $C/nerf.c $B/sim_n.c $B/h6.o && cc ${=W} -DPROF -o $B/asmp_$D host/asm.c host/stub.c $C/game.c $C/nerf.c $B/sim_n.c $B/h6p.o || exit 1; done
for D in ${=DICTS:-NWL23 CSW24}; do python3 tools/rom.py $D || exit 1; cc -O2 -g -w -DHOST -DDICT_$D -DTWIN -DPROF -DCLOCKS -DFEW=${FEW:-20} -DPRES=$P -DPRES6=$P -Ihost -I$C -Isrc -DMAXTOP=16 -o $B/rom_$D host/rom.c host/stub.c host/val.c $C/{game,nerf}.c $B/h6p.o || exit 1; done
