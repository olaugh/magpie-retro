#!/bin/zsh
# go.sh DICT SCRIPT...: runs the game (screen/test/shot.c has the words of a script) and makes a picture of each .raw in build/
cd "$(dirname "$0")"; X=$1; shift; mkdir -p build/pic; [[ build/shot -nt ../screen/test/shot.c ]] || cc -O2 -w -o build/shot ../screen/test/shot.c || exit 1
perl -e 'alarm 110; exec @ARGV' build/shot build/magpie_$X.nes build/magpie_$X.sym build/pic $@ || exit 1
for x in $@; do [[ $x == *.raw ]] && python3 -I ../screen/test/pic.py build/pic/$x build/pic/${x%.raw}.png ${K:-2} ${=TV}; done; true
