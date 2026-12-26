#!/bin/zsh
# mk.sh NAME MAIN "BANK:FILE ..." : compiles, links, adds the data
# JOBS=n: so many compilers at a time. What SDCC makes of each file goes through regcheck.py: SDCC 4.6 can leave a pointer in a register that it then uses for something else
cd "$(dirname "$0")"; room() { while (( ${#jobstates} >= ${JOBS:-14} )); do sleep 0.05; done }; B=../../tools-dl/gbdk/gbdk/bin; C=../../common; F=(-msm83:gb -I. -I$C -DCONSOLE_GB -DDICT_${DICT:-NWL23} ); O=(); D=build; if [[ $1 == magpie ]]; then F+=(-DCLOCKS); else D=build/obj.$1; mkdir -p $D; F+=(${=XF}); fi
$B/lcc -c -o build/gengb.o gengb.s && $B/lcc -c -o build/shadowgb.o shadowgb.s && $B/lcc -c -o build/leavesgb.o leavesgb.s || exit 1
for x in ${=3}; do b=${x%%:*}; f=${x#*:}; o=$D/$(basename $f .c).o; O+=($o)
  case $f in *engine.c|*lex.c) S=(-Wf--max-allocs-per-node${ALLOCS:-2000} -Wf--opt-code-speed);; *) S=(-Wf--max-allocs-per-node${ALLOCS:-20000} -Wf--opt-code-size);; esac      # the search for speed, the rest for size
  if [[ ! -e $o || $f -nt $o || $C/engine.h -nt $o || $C/app.h -nt $o || $C/game.h -nt $o || fastgb.h -nt $o || platform.h -nt $o ]]; then room; : > $o.old; [[ -e $o ]] && mv $o $o.old; X=(); [[ $b == 0 ]] || X=(-Wf-bo$b); { $B/lcc $F $S $X -S -o ${o%.o}.asm $f && python3 -I $C/tools/regcheck.py ${o%.o}.asm -- $C/*.[ch](N) *.[ch](N) && $B/lcc -c -o $o ${o%.o}.asm } & fi; done; wait; for o in $O; do [[ -e $o ]] || { echo "$o failed"; exit 1; }; done
$B/lcc -msm83:gb -Wm-yC -Wl-yt0x1B -Wl-yo16 -Wl-ya4 -Wl-b_DATA=0xC800 -Wl-m -Wl-j -o build/$1.tmp.gb $O build/gengb.o build/shadowgb.o build/leavesgb.o || exit 1
python3 -I rom.py build/$1.tmp.gb $C/build/${DICT:-NWL23}.gb.lex $C/build/${DICT:-NWL23}.gb.lvs build/$1.gb MAGPIE
