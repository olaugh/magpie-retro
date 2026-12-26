#!/bin/bash
# whole games by buttons: tools/robot.sh NAME SEED GAMES LEXICON(0 NWL23, 1 CSW24) WATCH [commands]
cd "$(dirname "$0")/.."; make -s build/robot.exe 2>&1 | grep -E 'rror|not for' | head -5; D=work/robot/$1; mkdir -p $D; echo "$2 $3 $4 $5" > $D/ROBOT; shift 5
python3 tools/mkdisc.py $D/r.bin build/robot.exe ROBOT=$D/ROBOT $(for l in NWL23 CSW24; do for e in GR LV WK; do echo $l.$e=words/$l.$e; done; done) > /dev/null || exit 1
[ $# = 0 ] && set -- u END 2000000; LIMIT=${LIMIT:-560} tools/run.sh $D/r.cue -sav $D -sym build/robot.sym "$@" > $D/log.txt 2>&1; echo "emulator: $?"; tail -${LINES_:-14} $D/log.txt
