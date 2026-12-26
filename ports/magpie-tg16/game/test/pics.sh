#!/bin/zsh
# game/test/pics.sh: pictures/game-*.png, real positions from the robot's games, twice as large. nth LABEL N: the Nth picture the robot took under that name
cd "$(dirname "$0")/../.."; T=build/shots; mkdir -p $T; rm -f build/shots/*.ppm(N)          # else the count goes by an older run
(build/robot_CSW24 CSW24 1000 1010 -shots $T/c > /dev/null) & (build/robotm_NWL23 NWL23 2000 2010 -mine -shots $T/m > /dev/null) & wait
nth() { f=($T/$1[0-9]*-${~2}.ppm(N)); python3 -I tools/png.py $f[$3] pictures/game-$4.png 2; }
source game/test/pics.list
python3 -I game/test/gaps.py $T/*a_turn*.ppm $T/*simming.ppm
