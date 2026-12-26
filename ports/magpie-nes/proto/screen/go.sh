#!/bin/zsh
cd /private/tmp/claude-501/nes
for m in dark light; do python3 -I scr/mock.py $m ${1:-0} $2 && (cd scr; ca65 -o demo.o demo.s && ld65 -C demo.cfg -o demo_$m.nes demo.o) && perl -e 'alarm 30; exec @ARGV' mesen/nx scr/demo_$m.nes 60 scr/$m.ppm && python3 -I scr/png.py scr/$m.ppm scr/$m.png 3; done
