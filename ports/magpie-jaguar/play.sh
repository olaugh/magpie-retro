#!/bin/bash
# MAGPIE for the Jaguar in a window: ./play.sh [full] [fast] [pal]
#   full: the whole screen; fast: without the emulator's models of time (quicker than a console); pal: a European console
# Keys: arrows; X or space A; C or backspace B; Z or A the C button; 0-9; - for *, = for #; return OPTION; P PAUSE; F the whole screen. A USB pad works too.
cd "$(dirname "$0")"; o=
for a in "$@"; do case $a in full|fast|pal) o="$o -$a";; *) sed -n '2,4p' "$0"; exit 1;; esac; done
[ -x emu/play ] || DEVELOPER_DIR=/Library/Developer/CommandLineTools make -C emu play || exit 1
[ -f build/magpie.j64 ] || make -j4 build/magpie.j64 || exit 1
mkdir -p saves; exec emu/play build/magpie.j64 -sav saves/magpie.ee $o $PLAYARGS
