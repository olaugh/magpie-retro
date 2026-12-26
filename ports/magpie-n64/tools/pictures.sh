#!/bin/bash
# pictures/: the game itself in the emulator, from two saved games (samplepos/*.sav), by its buttons. The drawing is that of the console's own chip as paraLLEl-RDP does it; nothing is drawn by the Mac
cd "$(dirname "$0")/.."; O=${O:-pictures}; W=work/pictures/$(basename $O); mkdir -p $W $O; I=${I:-build/MAGPIE.z64}       # O: another place for the pictures, I: another image
d() { for ((i = 0; i < $1; i++)); do printf 'k down 4 '; done; }
opts="k start 5 f 20 $(d 6) k a 4 f 20"; go() { cp samplepos/$1.sav $W/s.sav; shift; tools/run.sh $I -q -sav $W/s.sav f 260 k start 5 f 150 "$@" > $W/log.txt 2>&1; }
go turn s $W/turn_3d.ppm hold r f 4 k r+cl 4 f 30 k r+cr 4 f 30 k r+a 4 f 20 hold r f 5 s $W/laid.ppm hold - f 10 hold b f 50 hold - f 30 $opts s $W/options.ppm k a 4 f 10 k b 4 k b 4 f 20 s $W/turn_light.ppm
go turn $opts $(d 8) k a 4 f 10 k b 4 k b 4 f 30 s $W/turn_flat.ppm k start 5 f 20 s $W/menu.ppm k up 4 k up 4 k a 5 f 20 s $W/new_game.ppm
go turn $opts $(d 9) k a 4 f 10 k b 4 k b 4 f 20 hold r f 4 k r+cl 4 f 30 hold r+cr f 2 s $W/moving.ppm
go review k a 4 f 60 s $W/review_game.ppm $(d 1) k a 4 f 40 s $W/review_turn.ppm k a 4 f 1000 s $W/simulation.ppm k cu 4 f 60 s $W/heat_map.ppm
for f in $W/*.ppm; do n=$(basename $f .ppm); [ $n = moving ] && python3 -c "
import sys; d = open(sys.argv[1], 'rb').read(); h, b = d.split(b'\n', 1); w, n = map(int, h.split()[1:3])
if n < 300: open(sys.argv[1], 'wb').write(b'P6 %d %d 255\n' % (w, n * 2) + b''.join(b[y * w * 3:(y + 1) * w * 3] * 2 for y in range(n)))" $f; python3 tools/ppm2png.py $f $O/$n.png; done
python3 tools/ppm2png.py $W/turn_3d.ppm $O/rack.png 60 400 330 75 3
