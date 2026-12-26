#!/bin/bash
# MAGPIE for the PlayStation in a window: ./play.sh [john] [full]
#   john: John's own disc, with his settings; full: the whole screen
# Keys: arrows; X or space cross; C or backspace circle; Z or A square; S triangle; Q L1, 1 L2, E R1, 3 R2; return START; tab SELECT; F the whole screen. A USB pad works too.
cd "$(dirname "$0")"; g=build/MAGPIE; s=saves/magpie; o=
for a in "$@"; do case $a in john) g=build/MAGPIE-JOHN; s=saves/john;; full) o="$o -full";; *) sed -n '2,4p' "$0"; exit 1;; esac; done
[ -x build/psxplay ] || tools/mkemu.sh || exit 1
[ -f $g.bin ] && [ -f $g.cue ] || make $g.bin || exit 1
mkdir -p $s; exec build/psxplay $g.cue -sav $s $o $PLAYARGS
