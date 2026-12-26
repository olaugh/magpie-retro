#!/bin/sh
# shots.sh: src/screen.c's pictures out of both emulators, four times as large, and the sheets
cd "$(dirname "$0")"; src/screen.sh || exit 1; for e in g h; do build/shot_$e build/screen.lnx build/s$e | tail -10; done
cd build; for f in sg_*.ppm sh_*.ppm; do ffmpeg -loglevel error -y -i $f -vf "scale=iw*4:ih*4:flags=neighbor" ${f%.ppm}.png; done
ffmpeg -loglevel error -y -i sg_0a.png -i sg_1a.png -i sg_0z.png -i sg_1z.png -filter_complex "[0][1]hstack[a];[2][3]hstack[b];[a][b]vstack" ../pictures/across.png; ffmpeg -loglevel error -y -i sg_0t.png -i sg_1t.png -i sg_2t.png -i sh_1t.png -filter_complex "hstack=4" ../pictures/turned.png
