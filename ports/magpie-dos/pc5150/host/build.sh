#!/bin/bash
# host/build.sh OUTDIR COMMON [flags]: the host programs that make tables and measure them. posgen: the frozen engine; pos86: engine86.c (search86.h) with
# flags; pair, var86: with small leaf tables beside the full one; l4: with leaves86.h
P=$(cd "$(dirname "$0")/.." && pwd); O=$1; C=${2:-/private/tmp/claude-501/dossnap/common}; shift 2; mkdir -p $O; W="-O2 -DHOST -DDICT_${DICT:-NWL23} -w"; H="$P/host/pos.c $P/host/stub.c"
for f in words size mkdawg mkleaves; do [ $O/$f -nt $P/host/$f.cpp ] || c++ -O2 -std=c++17 -w -o $O/$f $P/host/$f.cpp || exit 1; done
cc $W -I$C/host -I$C -o $O/posgen $H $C/engine.c $C/game.c &&
cc $W -DDAWG "$@" -I$P/host -I$P/src -I$C -o $O/pos86 $H $P/src/engine86.c $C/game.c &&
cc $W -DDAWG -DVARIANT -DL6 -I$P/host -I$P/src -I$C -o $O/var86 $H $P/src/engine86.c $C/game.c &&
cc $W -DDAWG -DLEAVES4 -DPRES=6490u -I$P/host -I$P/src -I$C -o $O/l4 $H $P/src/engine86.c $C/game.c &&
cc $W -DDAWG -DVARIANT -DL6 -I$P/host -I$P/src -I$C -o $O/pair $P/host/pair.c $P/src/engine86.c $C/game.c $P/host/stub.c -lm
