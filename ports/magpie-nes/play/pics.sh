#!/bin/zsh
# pics.sh: the pictures of ../dist/pictures, from a position of the sample game (../screen/build/g*.bin)
cd "$(dirname "$0")"; mkdir -p ../dist/pictures; g(){ RAM=$1 ./go.sh CSW24 ${@:2} > /dev/null; }
for v in dark:0 light:1; do n=${v%:*}; b=${v#*:}; python3 test/mkram.py CSW24 ../screen/build/g3.bin build/p3.$n 000${b}0002 ../screen/build/best.bin ../screen/build/kept.bin; CLOCK=214 python3 test/mkram.py CSW24 ../screen/build/g0.bin build/p0.$n 000${b}0012
g build/p3.$n 200 $n-title.raw a 300 $n-end.raw a 400 $n-summary.raw d 60 a 400 r 200 r 200 $n-review.raw a 900 $n-simulation.raw & g build/p0.$n 200 a 300 $n-game.raw T 80 $n-menu.raw & wait
for x in title game menu end summary review simulation; do cp build/pic/$n-$x.png ../dist/pictures/; done
python3 -I ../screen/test/sheet.py ../dist/pictures/$n.png 3 2 build/pic/$n-{title,game,menu,summary,review,simulation}.raw; done
