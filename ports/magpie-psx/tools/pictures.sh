#!/bin/bash
# pictures/: the game itself in the emulator, from two saved games (samplepos/*.mcr, a real game's, made by host/mksav.c and tools/mkcard.py), by its buttons. The drawing is that of the console's own chip as the emulator does it; nothing is drawn by the Mac
cd "$(dirname "$0")/.."; O=${O:-pictures}; W=work/pictures; rm -rf $W; mkdir -p $W $O
d() { for ((i = 0; i < $1; i++)); do printf 'k down 4 '; done; }
opts="k start 5 f 20 $(d 6) k x 4 f 20"; go() { N=$1; p=$2; I=$3; mkdir -p $W/$N; cp samplepos/$p.mcr $W/$N/$(basename $I).0.mcr; shift 3; tools/run.sh $I.cue -q -sav $W/$N f 700 k start 5 f 450 "$@" > $W/$N/log.txt 2>&1 || cat $W/$N/log.txt; }
M=build/MAGPIE
go 1 turn $M s $W/turn_3d.ppm hold r1 f 4 k r1+left 4 f 30 k r1+up 4 f 30 k r1+down 4 f 20 hold r1 f 5 s $W/laid.ppm hold - f 10 hold o f 50 hold - f 30 $opts s $W/options.ppm k x 4 f 10 k o 4 k o 4 f 20 s $W/turn_light.ppm &
go 2 turn $M $opts $(d 8) k x 4 f 10 k o 4 k o 4 f 30 s $W/turn_flat.ppm k start 5 f 20 s $W/menu.ppm k down 4 k down 4 k down 4 k down 4 k down 4 k down 4 k down 4 k down 4 k down 4 k x 5 f 20 s $W/new_game.ppm &
go 3 turn $M $opts $(d 9) k x 4 f 10 k o 4 k o 4 f 30 s $W/steady.ppm hold r1 f 4 k r1+left 4 f 30 hold r1+right f 5 s $W/moving.ppm &
go 4 turn-john build/MAGPIE-JOHN s $W/john.ppm &
wait
go 5 review $M f 700 s $W/review_game.ppm $(d 1) k x 4 f 1500 k x 4 f 300 s $W/review_turn.ppm k tri 4 f 60 s $W/heat_map.ppm k o 4 f 30 k x 4 f 300 s $W/simulation.ppm &
tools/run.sh $M.cue -q -sav $W f 420 s $W/loading.ppm > /dev/null & wait
for f in $W/*.ppm; do n=$(basename $f .ppm); python3 tools/ppm2png.py $f $O/$n.png; done
python3 tools/ppm2png.py $W/turn_3d.ppm $O/rack.png 60 400 330 75 3
