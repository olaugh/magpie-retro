#!/bin/bash
# bench.sh LEXICON GAMES SEED WHAT [prof]: host/same.c on the console and on the Mac: the same plays? And the console's times. WHAT: 1 searches, 2 simulations, 4 endgames, 8 one in the bag
cd "$(dirname "$0")/.." || exit 1; make build/bench.exe build/same > work/make.txt 2>&1 || { grep -v "^/opt" work/make.txt; exit 1; }
n=work/bench_$1_$3_$4; echo "$1 $2 $3 $4 0 " > $n.cfg; python3 tools/mkdisc.py $n.bin build/bench.exe CFG=$n.cfg $1.GR=words/$1.GR $1.LV=words/$1.LV $1.WK=words/$1.WK > work/make.txt
p=; [ "$5" = prof ] && p=-prof; nice build/psx $n.cue -q $p u "O END" ${FRAMES:-400000} clocks > $n.run
DATA=words/ OUT=$n.mac build/same $1 $2 $3 $4; python3 tools/times.py $n.run $n.mac
