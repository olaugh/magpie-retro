#!/bin/bash
# pictures/: the game itself in the emulator, from two saved games (samplepos/*.raw, a real game's, made by host/mksav.c and tools/mkcard.py), by its buttons. Drawn by the console's graphics chip as Dolphin does it; nothing is drawn by the Mac
cd "$(dirname "$0")/.."; O=pictures; W=work/pictures; mkdir -p $W/landing $O
d() { for ((i = 0; i < $1; i++)); do printf 'k down 4 '; done; }; opts="k start 5 f 20 $(d 6) k a 4 f 20"
go() { N=$1; cp samplepos/$2.USA.raw $W/$N.USA.raw; I=$3; shift 3; perl -e 'alarm 170; exec @ARGV' nice build/dolphin/Binaries/gcemu $I -sav $W/$N.USA.raw f 300 k start 5 f 250 "$@" > $W/$N.txt 2>&1 || cat $W/$N.txt; }
M=build/magpie.iso
go 1 turn $M s $W/turn_dark.ppm d r f 5 k cl 4 f 30 k cu 4 f 30 k cd 4 f 40 s $W/laying.ppm u r f 10 d b f 50 u b f 30 $opts s $W/options.ppm k a 4 f 10 k b 4 k b 4 f 20 s $W/turn_light.ppm &
go 2 turn $M $opts $(d 8) k a 4 f 10 k b 4 k b 4 f 30 s $W/turn_flat.ppm k start 5 f 20 s $W/menu.ppm $(d 7) k a 4 f 20 s $W/keys.ppm &
wait
go 3 turn $M $opts $(d 11) k a 4 f 5 k b 4 k b 4 f 20 k start 5 f 10 k down 4 k a 4 f 10 k down 4 k a 4 f 500 s $W/thinking.ppm k start 5 f 20 k a 4 f 1 $(for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14; do echo "f 3 s $W/landing/$i.ppm"; done) &
go 4 turn-john build/john.iso s $W/john.ppm &
wait
go 5 review $M s $W/review_end.ppm k a 4 f 3000 s $W/review_game.ppm $(d 1) k a 4 f 300 k a 4 f 700 s $W/simulation.ppm k y 4 f 60 s $W/heat_map.ppm &
perl -e 'alarm 100; exec @ARGV' nice build/dolphin/Binaries/gcemu $M f 200 s $W/title.ppm > /dev/null & wait
python3 tools/sheet.py $O/landing.png 3 $W/landing/{2,4,6,8,10,13}.ppm
for f in $W/*.ppm; do python3 tools/ppm2png.py $f $O/$(basename $f .ppm).png; done; python3 tools/ppm2png.py $W/turn_dark.ppm $O/rack.png 60 400 330 75 3; ls $O
