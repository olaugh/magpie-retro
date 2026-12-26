#!/bin/bash
# [DICT=CSW24 PREBYTES=32000] [CREF=1] tools/build.sh OUT.EXE [wcc flags]: play86.c and the engine for the 8088, medium model. CREF: the C search and leaves, no assembly
. "$(dirname "$0")/env.sh"; o=$1; shift; d=$W5150/obj.$(basename $o .exe); mkdir -p $d; rm -f $d/*.o
COMMON=${COMMON:-$P5/../../common}; F="-0 -mm -ox -s -zq -wcd=303 -DDICT_${DICT:-NWL23} -DDAWG -DPACKED -DLEAVES4 -DTABLE8 -DPREBYTES=${PREBYTES:-65520}u $* -i=$P5/src/dos -i=$P5/src -i=$COMMON -i=$INCLUDE"
[ -z "$CREF" ] && { for f in gen86 leaves86 cross86; do [ -f $P5/src/$f.asm ] && { nasm $AF -f obj -o $d/$f.o $P5/src/$f.asm || exit 1; }; done; F="$F -DASM86"; }
for f in $P5/src/play86.c $P5/src/load86.c $P5/src/clock86.c $P5/src/engine86.c $COMMON/game.c $P5/src/end86.c; do wcc $F -fo=$d/$(basename $f .c).o $f || exit 1; done
wlink system dos option quiet option stack=${STACK:-6k} option map=$d.map name $o $(for f in $d/*.o; do echo file $f; done); ls -l $o | awk '{print $5,$9}'
