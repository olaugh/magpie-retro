#!/bin/bash
# whole games by buttons: tools/robot.sh NAME SEED GAMES LEXICON(0 NWL23, 1 CSW24) WATCH [-4] [commands]
cd "$(dirname "$0")/.."; B=${B:-build}; make -s B=$B OPT="${OPT:--O2}" $B/robot.elf 2>&1 | grep 'error:' | head -5; D=work/robot/$1; mkdir -p $D; echo "$2 $3 $4 $5" > $D/ROBOT; W=words; m=$6; shift 6
python3 tools/mkrom.py $D/r.z64 ../tools-dl/n64-libdragon/libdragon/boot/bin/ipl3_prod.z64 $B/robot.elf ROBOT ROBOT=$D/ROBOT $(for l in NWL23 CSW24; do for e in NG LVS WK; do echo $l.$e=$W/$l.$e; done; done) > /dev/null || exit 1
[ $# = 0 ] && set -- u END 2000000; LIMIT=${LIMIT:-560} tools/run.sh $D/r.z64 $m ${DRAW:--novk} "$@" > $D/log.txt 2>&1; echo "emulator: $?"; grep -v '^O' $D/log.txt | tail -${LINES_:-14}
