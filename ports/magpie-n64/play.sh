#!/bin/bash
# MAGPIE for the Nintendo 64 in a window: ./play.sh [john] [4] [full]
#   john: John's own image, with his settings; 4: a console without the Expansion Pak (4 MB); full: the whole screen
# Keys: arrows; X or space A; Z or backspace B; I K J L the C buttons up, down, left, right; Q the L button, E the R button, W the Z button; return START; F the whole screen. A USB pad works too.
cd "$(dirname "$0")"; g=build/MAGPIE.z64; s=saves/magpie; o=
for a in "$@"; do case $a in john) g=build/MAGPIE-JOHN.z64; s=saves/john;; 4) o="$o -4";; full) o="$o -full";; *) sed -n '2,4p' "$0"; exit 1;; esac; done
[ -x build/n64play ] || tools/mkares.sh || exit 1
[ -f $g ] || make $g || exit 1
mkdir -p saves; export GRANITE_VULKAN_LIBRARY=${GRANITE_VULKAN_LIBRARY:-/opt/homebrew/lib/libMoltenVK.dylib}
exec build/n64play $g -sav $s.sav $o $PLAYARGS
