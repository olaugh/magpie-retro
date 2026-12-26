#!/bin/zsh
# mk.sh NAME "BANK:FILE ...": a ROM in build/$DICT/NAME.sms (GG=1: .gg). XF: more flags
cd "$(dirname "$0")"; B=../tools-dl/gbdk/gbdk/bin; C=../common; D=${DICT:-CSW24}; N=$1; O=build/$D/$N; mkdir -p $O; T=sms; [[ -n $GG ]] && T=gg
python3 -I tools/mkinc.py build/$D.d68 $O/banks.inc $O/banks.h
print -r -- "#define CRS_AT __at(0x9E00)
#define GAME_AT __at(0xA600)
#define PHASE ${PHASE:-}
#define PRELIM ${PRELIM:-0xBF90u}
#define RAMCTL (*(volatile unsigned char *)0xFFFC)" >> $O/banks.h
F=(-mz80 --std-sdcc99 --disable-warning 84 --disable-warning 85 --disable-warning 110 -I src -I $C -I $O -DDICT_$D -DASM86 -DDAWG -DLEAVES4 -DMAXTOP=16 --include banks.h ${=XF}); [[ -n $GG ]] && F+=(-DGG)
R=()
for a in crt0 searchz linesz leavesz mul tables ${=ASMS}; do [[ $a == tables ]] || cp src/$a.s $O/$a.asm; (cd $O && ../../../$B/sdasz80 -plosgff $a.rel $a.asm) || exit 1; R+=($O/$a.rel); done
typeset -U BB; BB=(); for x in ${=2}; do b=${x%%:*}; [[ $b != 0 ]] && BB+=(-Wl-b_CODE$b=0x${b}4000); f=${x#*:}; r=$O/$(basename $f .c).rel; R+=($r); s=(); [[ $b != 0 ]] && s=(--codeseg CODE$b --constseg ${CONST:-CODE$b}); m=--opt-code-size; [[ -n $SPEED && $f == *engine86.c ]] && m=--opt-code-speed; $B/sdcc $F $s $m --max-allocs-per-node ${ALLOCS:-3000} -c -o $r $f 2>&1 | grep -v "^$" & done; wait
$B/sdcc -mz80 --no-std-crt0 --code-loc 0x0200 --data-loc 0xC600 -Wl-b_TABLES=0x0400 -Wl-b_CODE=0x0E00 $BB -L ../tools-dl/gbdk/gbdk/lib/z80 -lz80.lib -o $O/$N.ihx $R 2>&1 | head -20
grep -E "^ *_?[A-Z_0-9]+ +[0-9A-F]{8} +[0-9A-F]{8} =" $O/$N.map | awk '$3!="00000000"{print $1,$2,$5}' | tr '\n' ';'; echo
python3 -I tools/mkrom.py $O/$N.ihx build/$D.d68 build/$D.lv4 ${WK:--} build/$D/$N.$T $T
