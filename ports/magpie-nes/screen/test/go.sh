#!/bin/zsh
# go.sh SCRIPT...: builds, runs, makes a picture of each .raw in build/. See test/shot.c for the words
cd "$(dirname "$0")/.."; [[ -z $NOBUILD ]] && { python3 -I build.py ${DICT:-CSW24} || exit 1; }; python3 -I test/n5h.py; [[ build/shot -nt test/shot.c ]] || cc -O2 -w -o build/shot test/shot.c || exit 1
perl -e 'alarm 100; exec @ARGV' build/shot ${ROM:-build/demo.nes} build/demo.sym build $@ || exit 1
for x in $@; do [[ $x == *.raw ]] && python3 -I test/pic.py build/$x build/${x%.raw}.png ${K:-3} ${=TV}; done; true
