#!/bin/zsh
# gallery.sh [light]: every kind of panel, from the demo cartridge, into build/G-*.raw (light: build/H-*.raw), two runs side by side
cd "$(dirname "$0")/.."; P=G; O=(); [[ $1 == light ]] && { P=H; O=(d5 a 40 d a 150 b 60 u5 30); }
S(){ perl -e 'alarm 110; exec @ARGV' build/shot build/demo.nes build/demo.sym build 150 $O $@ | tail -1; }
S $P-title.raw T 900 $P-pos1.raw u2 r3 a 20 l a 30 $P-laying.raw T 30 a 60 $P-noword.raw r2 a 30 $P-word.raw T 40 $P-menu.raw d3 a 40 $P-unseen.raw a 30 T 30 d6 a 40 $P-options.raw a 120 d2 a 140 d a 60 $P-bare.raw b 40 T 40 d a 40 r a 20 r2 a 20 $P-exchange.raw &
S s 20 T 900 $P-pos2.raw d5 a 20 l a 40 $P-blank.raw a 40 $P-blanklaid.raw &
wait
S s2 20 T 900 $P-pos3.raw b 20 T 30 d7 a 40 $P-sure.raw & S d4 a 30 $P-timed.raw u3 a 60 $P-new.raw d a 200 $P-clocks.raw 300 $P-clocks2.raw &
wait
S s3 30 $P-title4.raw T 300 $P-over.raw a 60 $P-reviewing.raw 400 $P-summary.raw a 700 $P-turn1.raw a 300 $P-simming.raw b 60 r4 100 $P-turn5.raw d 60 $P-turn5b.raw r 200 $P-turn6.raw a 20 $P-analyzing.raw
