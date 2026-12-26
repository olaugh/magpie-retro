#!/bin/zsh
# tools/bench.sh N|C POSITIONS BITS SAMPLES [options]: jag/bench.c's program with these numbers
d=${0:A:h}; l=0; [[ $1 = C ]] && l=1; p=$1 n=$2 b=$3 s=$4; shift 4
$d/run.sh bench$p "$@" f 30 poke bench_v $l poke bench_v+4 $n poke bench_v+8 $b poke bench_v+12 $s poke bench_go 1 u bench_done 1 ${FRAMES:-200000} 2>&1 | grep -v "CD. disk\|CRASH"
