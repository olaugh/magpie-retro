#!/bin/sh
# test/modes.sh: disks that start in each kind of screen: $B/modes/LEX-{h,l}{4,16}{d,l}.adf (hires or interlaced, colors, dark or light). STYLED=1: with plays by weight and color
cd "$(dirname "$0")/.."; B=${B:-/private/tmp/claude-501/m68k/am}; C=${COMMON:-$PWD/common}/build; mkdir -p $B/modes
for lex in NWL23 CSW24; do for la in 0 1; do for pl in 2 4; do for li in 0 1; do n=$lex-$([ $la = 1 ] && echo l || echo h)$([ $pl = 4 ] && echo 16 || echo 4)$([ $li = 1 ] && echo l || echo d)
  python3 -I -c "import sys,struct;sys.stdout.buffer.write(b'MGP1'+bytes([0,$li,0,0,0,2,0,0,1,$la,$pl,$([ $lex = CSW24 ] && echo 1 || echo 0),${STYLED:-0},0,0,0]))" > $B/modes/prefs
  W=""; [ $lex = NWL23 ] && W="$C/NWL23.wk=NWL23.wk"
  python3 -I ../tools/exe/mkadf.py $B/modes/$n.adf -b $B/boot.bin -n MAGPIE $B/ss=s/startup-sequence $B/MAGPIE=MAGPIE ../engine2/build/$lex/$lex.d68=$lex.d68 ../engine2/build/$lex/$lex.lv4=$lex.lv4 $B/modes/prefs=MAGPIE.prefs $W > /dev/null
done; done; done; done
