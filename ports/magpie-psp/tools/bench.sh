#!/bin/bash
# host/same.c on the PSP (PPSSPP without a window) and on the Mac: tools/bench.sh NAME LEXICON GAMES SEED WHAT CLOCK [MODEL [MEMORY]]
# MODEL: PACE:MISS:WRITEBACK for tools/ppsspp-model.patch, e.g. 141:72:0; "" the emulator as it is (one cycle an instruction, no caches). Says whether both found the same, then the times
[ $# -ge 6 ] || { echo "usage: see the top"; exit 1; }; set -u
P=${PSPWORK:-/private/tmp/claude-501/psp}; n=$1; M="$P/run/$n"; D=$M/PSP/GAME/MAGPIE; mkdir -p "$D"; rm -f "$D"/*.OUT
make -s -C "$(dirname "$0")/.." "$P/build/same" "$P/build/bench/EBOOT.PBP" || exit 1; cp $P/build/bench/EBOOT.PBP $D/; for e in GDG LEX LVS WK; do [ -f $D/$2.$e ] || cp -c $P/data/$2.$e $D/; done; echo "$2 $3 $4 $5 $6" > $D/SAME.CFG
[ -n "${7:-}" ] && export PSPMODEL=$7
$P/build-ppsspp/PPSSPPHeadless --memstick=$M --cpu=${CPU:-interpreter} --graphics=software --timeout-wall=${LIMIT:-560} $D/EBOOT.PBP > $M/log.txt 2>&1; rc=$?
unset PSPMODEL; DATA=$P/data/ OUT=$M/host.out $P/build/same $2 $3 $4 $5
if cmp -s $M/host.out $D/SAME.OUT; then echo "$n: $2 same as the Mac: $(wc -l < $M/host.out | tr -d ' ') lines, $(grep -c '^.*one ' $M/host.out) searches, $(grep -c '^sim' $M/host.out) simulations"; else echo "$n: DIFFERENT (emulator's rc $rc)"; diff $M/host.out $D/SAME.OUT | head -5 | cut -c1-300; fi; cat $D/TIME.OUT; grep MODEL $M/log.txt | tail -1
