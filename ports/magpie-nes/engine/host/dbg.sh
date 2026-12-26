#!/bin/zsh
cd "$(dirname "$0")/.."; D=$1; cc -O1 -g -w -DHOST -DDICT_$D -DTWIN -DMAXTOP=16 -Ihost -I../../common -Isrc -DPROF -o build/dbg host/dbg.c host/stub.c ../../common/{game,nerf}.c build/sim_n.c -xc tools/n5.c && ./build/dbg $D ../../common $2 $3 $4
