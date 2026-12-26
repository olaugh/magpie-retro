#!/bin/bash
# host/check.sh OUT [COMMON]: the tables for both dictionaries, and the programs that check the engine on the Mac, in OUT:
#   NWL23.pdw .lv8, CSW24.pdw .lv8    the 5150's words and leaves     x88    the emulated 8088
#   play_full, play_NWL23, play_CSW24 play86.c with the C search (search86.h): the consoles' leaves; the 5150's
#   judge_full, judge_NWL23 ..        the consoles' engine as the judge: as it is; with leaves86.h
P=$(cd "$(dirname "$0")/.." && pwd); O=$1; C=${2:-${COMMON:-$P/../../common}}; mkdir -p $O; W="-O2 -DHOST -w -I$P/host -I$P/src -I$C"
for f in words mkpack x88 mklists; do [ -f $P/host/$f.cpp ] && { [ $O/$f -nt $P/host/$f.cpp ] || c++ -O2 -std=c++17 -w -o $O/$f $P/host/$f.cpp || exit 1; }; done
for D in NWL23 CSW24; do [ -s $O/$D.pdw ] || { $O/words $C/build/$D.gen.lex $O/$D.txt && $O/mkpack $O/$D.txt $O/$D.0.pdw && python3 -I $P/host/mklv8.py $C/build/$D.gen.lvs $O/$D.lv8 || exit 1; }; done
# the consoles' engine with the 5150's leaves: leaves_c from leaves86.h, and the likeliest letters for two blanks from leaves of four, not five
python3 -I - $C/engine.c $O/engine_small.c <<'PY' || exit 1
import sys; s=open(sys.argv[1]).read()
def sub(a,b):
    global s; assert s.count(a)==1,a; s=s.replace(a,b)
sub("#if !defined(LEAVES) || defined(CHECKL)","#include \"leaves86.h\"\n#if 0"); i=s.index("COLD static void likes("); j=s.index("COLD static u8 liked("); t=s[i:j]
for a,b in (("s[4]","s[5]"),("n < 4 ? n : 4","n < 3 ? n : 3"),("c == 4","c == 3"),("c = 5","c = 4")): assert t.count(a)==1,a; t=t.replace(a,b)
s=s[:i]+t+s[j:]; open(sys.argv[2],"w").write(s)
PY
E="$P/src/play86.c $P/src/load86.c $P/src/engine86.c $C/game.c $C/sim.c"; J="$P/host/judge.c $C/game.c $C/sim.c"
cc $W -DDICT_NWL23 -DDAWG -DPACKED -DFULL -o $O/play_full $E && cc $W -DDICT_NWL23 -o $O/judge_full $J $C/engine.c || exit 1
for D in NWL23 CSW24; do cc $W -DDICT_$D -DDAWG -DPACKED -DLEAVES4 -DTABLE8 $X -DPREBYTES=$([ $D = NWL23 ] && echo 65520 || echo 32000) -o $O/play_$D $E && cc $W -DDICT_$D -DTABLE8 -o $O/judge_$D $J $O/engine_small.c || exit 1; done
# the words again, laid out for the arcs the search follows most (300 games)
for D in NWL23 CSW24; do [ -s $O/$D.pdw ] || { cc $W -DDICT_$D -DDAWG -DPACKED -DLEAVES4 -DTABLE8 -DCOUNTS -o $O/count_$D $E && (cd $O && ./count_$D $D.0.pdw $D.lv8 z.pl z.txt 1000 1300 0 0 1 12 0 && mv counts.bin $D.counts && ./mkpack $D.txt $D.pdw 15 $D.counts 70) || exit 1; }; done
# same_*: both engines with one order among plays of the same value (each finds them in its own order otherwise): the judge's "different" has to be 0
python3 -I $P/host/canon.py $P/src/engine86.c $O/canon_86.c && python3 -I $P/host/canon.py $C/engine.c $O/canon_full.c && python3 -I $P/host/canon.py $O/engine_small.c $O/canon_small.c || exit 1
E="$P/src/play86.c $P/src/load86.c $O/canon_86.c $C/game.c $C/sim.c"
cc $W -DDICT_NWL23 -DDAWG -DPACKED -DFULL -o $O/same_play_full $E && cc $W -DDICT_NWL23 -o $O/same_judge_full $J $O/canon_full.c || exit 1
for D in NWL23 CSW24; do cc $W -DDICT_$D -DDAWG -DPACKED -DLEAVES4 -DTABLE8 -DPREBYTES=$([ $D = NWL23 ] && echo 65520 || echo 32000) -o $O/same_play_$D $E && cc $W -DDICT_$D -DTABLE8 -o $O/same_judge_$D $J $O/canon_small.c || exit 1; done
# lay_*: the same two engines, and what check_play says of plays laid by hand. wordok: every word of the list and altered ones
cc $W -DDICT_NWL23 -DLAY -DDAWG -DPACKED -DFULL -o $O/lay_play_full $E && cc $W -DDICT_NWL23 -DLAY -o $O/lay_judge_full $J $O/canon_full.c || exit 1
for D in NWL23 CSW24; do cc $W -DDICT_$D -DLAY -DDAWG -DPACKED -DLEAVES4 -DTABLE8 -o $O/lay_play_$D $E && cc $W -DDICT_$D -DLAY -DTABLE8 -o $O/lay_judge_$D $J $O/canon_small.c && cc $W -DDICT_$D -DDAWG -DPACKED -DLEAVES4 -DTABLE8 -o $O/wordok_$D $P/host/wordok.c $P/src/load86.c $P/src/engine86.c $C/game.c $C/sim.c || exit 1; done
