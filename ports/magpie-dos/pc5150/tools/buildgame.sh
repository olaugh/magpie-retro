#!/bin/bash
# tools/buildgame.sh OUTDIR [wcc flags]: MAGPIE.EXE for the 5150, and MAGPIE.FNT. One program for both dictionaries; medium model (one segment of data), Open Watcom and nasm.
# TABLES=dir: takes the sums of the word files there anew (src/sums86.h). ROBOT=1: ROBOT.EXE, with the test's player in it (src/robot86.c). STACK=2048
# WEIGHTS=1: with PLAYS STYLED (shared/by_weight.h). It is left out here: with CSW24 all memory left over is the table of beginnings, and it would take 1.7 KB of that
. "$(dirname "$0")/env.sh"; o=$1; shift; COMMON=${COMMON:-$P5/../../common}; D=$P5/..; n=MAGPIE; [ -n "$ROBOT" ] && n=ROBOT; d=$o/obj.$n; mkdir -p "$d"; W=1; [ -n "$WEIGHTS" ] && W=
python3 -I $P5/tools/mkfnt.py $D/screen "$d/fonts86.c" "$o/MAGPIE.FNT" ${W:+NOWEIGHTS} || exit 1
[ -n "$TABLES" ] && { python3 -I $P5/tools/mksums.py "$TABLES" $P5/src/sums86.h || exit 1; }
R=$(cd "$COMMON" && pwd); objs=(); DEF="-DGAME -DDICT_BOTH -DDAWG -DPACKED -DLEAVES4 -DTABLE8 -DASM86 -DONLYSMALL -DONELEVEL -DLAZY -DLIMITS -DFEWBEST -DFONTLOAD -DKEPT_AT -DSCRATCH -DMAXTOP=16 -DARMS=6 -DNBEST=5 -DENDPLAY=24 -DENDREVIEW=24 -DENDDEEP=100 -DENDMOST=30 -DMOVEMOST=15 -DTWOBLANK=12 -DSIMBLANKS=4 -DSIMPIECE=1 -DSIMSHOW ${W:+-DNOWEIGHTS} ${ROBOT:+-DROBOT}"
F="-0 -mm -zm -s -zq -zc -wcd=303 -wcd=202 -wcd=201 -w3 -fr=/dev/null -za99 $DEF $* -i=$P5/src/dos -i=$P5/src -i=$D/shared -i=$D/screen -i=$COMMON -i=$INCLUDE"
for f in gen86 leaves86 crit86; do nasm -f obj -o "$d/a_$f.o" $P5/src/$f.asm || exit 1; objs+=(file "$d/a_$f.o"); done
one() { local b=$(basename "$1" .c); objs+=(file "$d/$b.o"); wcc $F -$2 -dENGINE_C="\"$R/engine.c\"" -dGAME_C="\"$R/game.c\"" -dREVIEW_C="\"$R/review.c\"" -fo="$d/$b.o" "$1" || exit 1; }
for f in main86 clock86 load86 engine86 game86 review86 ${ROBOT:+robot86}; do one $P5/src/$f.c $(case $f in (engine86) echo ox;; (robot86) echo ohs;; (*) echo os;; esac); done
one "$d/fonts86.c" os
for f in $D/shared/{ui,panel,show,text,files,in_dos,sim}.c $D/screen/{video,pixels,draw,layout}.c; do case $f in *pixels*|*draw*|*sim*) one $f ox;; *) one $f os;; esac; done
wlink system dos option quiet option stack=${STACK:-2048} option map="$d/$n.map" option eliminate name "$o/$n.EXE" "${objs[@]}" || exit 1; ls -l "$o/$n.EXE" | awk '{print $5,$9}'
