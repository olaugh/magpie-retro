#!/bin/zsh
# build.sh [OUTDIR]: builds twoway and the graphs it reads. C= the engine's common/ (a frozen copy)
P=${0:a:h}; O=${1:-/private/tmp/claude-501/twodawg}; C=${C:-/private/tmp/claude-501/dossnap/common}; W=$P/../../tools-dl/nerf/CSW24_wordfeats.csv; mkdir -p $O && cd $O || exit 1
clang++ -O2 -std=c++17 -w -o mkgraph $P/mkgraph.cpp && ./mkgraph $W f.g f && ./mkgraph $W b.g b
python3 -I $P/count_engine.py $C/engine.c engine_count.c && clang -O2 ${=X} -w -DHOST -DDICT_CSW24 -DBUILD="\"$C/build\"" -I$O -I$C/host -I$C -o ${N:-twoway} $P/twoway.c $C/game.c -lm
