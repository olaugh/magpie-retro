#!/bin/bash
# MAGPIE for the Neo Geo in a window: ./play.sh [mine] [full] [arcade]
#   mine: the owner's version (vowels first, upper case blanks with a red outline, plays styled); full: the whole screen; arcade: an MVS board instead of the home console
# Keys: arrows; X or space A; C or backspace B; Z or A the C button; V or D the D button; return START; tab SELECT; F the whole screen. A USB pad works too.
cd "$(dirname "$0")"; o= n=magpie
for a in "$@"; do case $a in full) o="$o -full";; arcade) o="$o -mvs";; mine) n=magpie-john;; *) sed -n '2,4p' "$0"; exit 1;; esac; done
[ -f build/bios/aes.zip ] || tools/mkemu.sh || exit 1
[ -x tools/play ] || tools/mkplay.sh || exit 1
[ -f build/$n.neo ] || make -j4 build/$n.neo || exit 1
mkdir -p saves/$n; exec tools/play build/$n.neo -sav saves/$n $o $PLAYARGS
