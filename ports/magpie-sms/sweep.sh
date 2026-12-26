#!/bin/zsh
# sweep.sh: what less cartridge RAM, or fewer letters for a blank, does to the times. The records' judge counts plays other than the best as wrong where a blank is limited
cd "$(dirname "$0")"; export GAMES=${GAMES:-60} MAX=1200000 ALLOCS=1000
one() { export NAME=$1; shift; eval "export $*"; ./build.sh | tail -1 >/dev/null; echo "== $NAME $*
$(./verify.sh 2>&1 | grep -v '^game')"; }
(one ram32 PRELIM=0xBF90u; one ram8 PRELIM=0x9F90u; one ram2 PRELIM=0x8790u) & (one few12 XF=-DFEW=12; one few8 XF=-DFEW=8; one few4 XF=-DFEW=4) & wait
