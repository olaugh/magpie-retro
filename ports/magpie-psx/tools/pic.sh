#!/bin/bash
# one look at the game: tools/pic.sh CARD.mcr commands ... ; the pictures are named by s work/pic/NAME.ppm and become .png
cd "$(dirname "$0")/.."; W=work/pic; mkdir -p $W/card; rm -f $W/*.ppm; I=${I:-build/MAGPIE.cue}; cp "$1" "$W/card/$(basename $I .cue).0.mcr"; shift; tools/run.sh $I -sav $W/card -sym build/magpie.sym "$@"; for f in $W/*.ppm; do python3 tools/ppm2png.py $f ${f%.ppm}.png; done
