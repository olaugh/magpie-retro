#!/bin/bash
# MAGPIE for the GameCube in a window: ./play.sh [john] [full]
#   john: John's own disc, with his settings; full: the whole screen
# Keys: arrows; X or space A; C or backspace B; Z or A the X button; S the Y button; Q the L button, E the R button, W or tab the Z button; I K J L the C stick; return START; F the whole screen. A USB pad works too.
cd "$(dirname "$0")"; g=build/magpie.iso; s=saves/magpie; o=
for a in "$@"; do case $a in john) g=build/john.iso; s=saves/john;; full) o="$o -full";; *) sed -n '2,4p' "$0"; exit 1;; esac; done
[ -x build/dolphin/Binaries/gcplay ] || tools/mkemu.sh || exit 1
[ -f $g ] || make $g || exit 1
mkdir -p saves; exec build/dolphin/Binaries/gcplay $g -sav $s.USA.raw $o $PLAYARGS
