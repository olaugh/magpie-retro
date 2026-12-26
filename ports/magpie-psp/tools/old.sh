#!/bin/bash
# the Mac's build of host/same.c with the Pentium's graph and engine.c's own search, to compare psp/fastpsp.h with: tools/old.sh [GAMES [SEEDS]]
cd "$(dirname "$0")/.."; W=${PSPWORK:-/private/tmp/claude-501/psp}; make -s $W/build/same $W/build/same_old || exit 1
for l in NWL23 CSW24; do for s in $(seq 1 ${2:-3}); do DATA=$W/data/ OUT=$W/run/new.out $W/build/same $l ${1:-8} $s 15; DATA=$W/data/ OUT=$W/run/old.out $W/build/same_old $l ${1:-8} $s 15; if cmp $W/run/new.out $W/run/old.out; then echo "$l seed $s: the same, $(grep -c one $W/run/new.out) searches, $(tail -1 $W/run/new.out)"; else diff $W/run/new.out $W/run/old.out | head -4 | cut -c1-300; fi; done; done
