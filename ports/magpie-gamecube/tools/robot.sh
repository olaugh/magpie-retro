#!/bin/bash
# whole games by buttons: tools/robot.sh NAME SEED GAMES LEXICON(0 NWL23, 1 CSW24) WATCH CLOCK(0 none, 1 2 3: 5 10 25 minutes) LEVEL LEVEL2 (0 to 6, 9 by the seed) [commands]; then every play is checked by tools/checkgame.py
cd "$(dirname "$0")/.."; N=$1; make -s build/robot.dol 2>&1 | grep -E 'error' | head -5; D=work/robot; mkdir -p $D; echo "$2 $3 $4 $5 ${6:-0} ${7:-9} ${8:-9}" > $D/$N.cfg; shift 8 2>/dev/null || shift $#
python3 tools/mkdisc.py $D/$N.iso build/loader.bin build/robot.dol ROBOT=$D/$N.cfg $(for l in NWL23 CSW24; do for e in GR LV WK; do echo $l.$e=words/$l.$e; done; done) > /dev/null || exit 1
[ $# = 0 ] && set -- w END 2000000000; perl -e 'alarm shift; exec @ARGV' ${LIMIT:-3000} nice build/dolphin/Binaries/gcemu $D/$N.iso -v ${VID:-null} "$@" > $D/$N.txt 2>&1; echo "emulator: $?"; rm -f $D/$N.iso; grep -v '^T ' $D/$N.txt | tail -${LINES_:-14}; python3 -I tools/checkgame.py $D/$N.txt
