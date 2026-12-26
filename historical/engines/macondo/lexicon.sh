#!/bin/bash
# lexicon.sh NAME WORDS: the word graphs of a list for every version built, made by Macondo's own tools:
# to 0.5.0 each version's cmd/make_gaddag; from 0.6 on (.kwg, for which those releases had no maker) the engine of 1.1.0.
set -e; cd "$(dirname "$0")"; N=$1; L=$2; W=$PWD/work; . work/env.sh; K=$W/macondo-1.1.0/data; mkdir -p $K/lexica/gaddag
[ -f $K/lexica/gaddag/$N.kwg ] || printf 'setoption name DataPath value %s\nlexicon make %s from %s\nquit\n' $K $N $L | $W/bin/macondo-zig-1.1.0
for D in $W/macondo-[0-9]*; do V=${D##*-}; [ -d $D/data ] || continue; mkdir -p $D/data/lexica/{gaddag,dawg}
case $V in 0.[2345].*) [ -d $D/cmd/make_gaddag ] || continue; [ -f $D/data/lexica/gaddag/$N.gaddag ] && continue; T=$(mktemp -d $W/make.XXXX); ln -s $L $T/$N.txt
  (cd $D && go build -o $T/mk ./cmd/make_gaddag); (cd $T; nice ./mk -filename $N.txt >/dev/null 2>&1; mv out.gaddag $D/data/lexica/gaddag/$N.gaddag; nice ./mk -type dawg -filename $N.txt >/dev/null 2>&1; mv out.dawg $D/data/lexica/dawg/$N.dawg); rm -r $T;;
*) [ $V = 1.1.0 ] || ln -sf $K/lexica/gaddag/$N.kwg $D/data/lexica/gaddag/$N.kwg;; esac; done
