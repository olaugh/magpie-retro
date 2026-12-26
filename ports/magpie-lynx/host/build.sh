#!/bin/sh
# host/build.sh: what runs on the Mac: the reference as one object, and the test of the search's C
set -e; cd "$(dirname "$0")/.."
for D in CSW24 NWL23; do
 : > build/refnames.h; F="-O2 -w -DHOST -DDICT_$D -DLEAVESX -Iref -include build/refnames.h"
 cc $F -c -o build/refall_$D.o host/refall.c; nm -gU build/refall_$D.o | awk '$3 !~ /^_ref_|^_poolw$|^_rtile$/ {n = substr($3, 2); print "#define " n " r__" n}' > build/refnames.h
 cc $F -c -o build/refall_$D.o host/refall.c
 cc -O2 -g -Wall -Wno-misleading-indentation -Wno-parentheses -Wno-unused -DHOST -DDICT_$D -o build/teng_$D host/teng.c host/hw.c src/eng.c src/res.c build/refall_$D.o
done
