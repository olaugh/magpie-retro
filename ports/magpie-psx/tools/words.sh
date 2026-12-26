#!/bin/bash
# The words: ../common/build's NWL23 and CSW24, as the other consoles have them, and as plain lists from ../magpie-lynx/build, to words/src; from these the graph, the leaves and the table of the rated players in this console's form, to words/ (copyrighted: not for publishing). words.sh [DIR]: to another place
set -e; cd "$(dirname "$0")/.."; O=${1:-words}; mkdir -p words/src build "$O"
c++ -O2 -std=c++17 -w -o build/mkgraph host/mkgraph.cpp
for l in NWL23 CSW24; do s=words/src/$l
  for e in LEX:gen.lex LVS:gen.lvs WK:wk; do [ -f $s.${e%%:*} ] || cp "../common/build/$l.${e#*:}" $s.${e%%:*}; done; [ -f $s.txt ] || cp ../magpie-lynx/build/$l.txt $s.txt
  build/mkgraph $s.txt $s.LVS "$O/$l.GR" "$O/$l.LV"
  d=; [ $l = CSW24 ] && d=-DDICT_CSW24; cc -O2 -std=gnu99 -w -fcommon $d -Iengine -Icommon -I../common/build -o build/mkwk_$l host/mkwk.c; build/mkwk_$l $s.txt $s.WK "$O/$l.WK"
done
