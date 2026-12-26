#!/bin/bash
# whole games by a hand's work: tools/robot.sh NAME SEED GAMES LEXICON(0 NWL23, 1 CSW24) WATCH CLOCK(0 none, 1 2 3: 5 10 25 minutes) LEVEL LEVEL2 (0 to 6, 9 by the seed) [commands]; then every play is checked by tools/checkgame.py.
# The seed's rest by 4 says what is held: 0 a GameCube pad, 1 a remote that points, 2 one held sideways, 3 a Classic Controller. PROG=robot
cd "$(dirname "$0")/.."; N=$1; D=work/robot; mkdir -p $D; C="$2 $3 $4 $5 ${6:-0} ${7:-9} ${8:-9}"; shift 8 2>/dev/null || shift $#
python3 tools/setcfg.py build/${PROG:-robot}.dol $D/$N.dol "$C" || exit 1
[ $# = 0 ] && set -- w END 2000000000; perl -e 'alarm shift; exec @ARGV' ${LIMIT:-3000} nice build/dolphin/Binaries/wiiemu $D/$N.dol -v ${VID:-null} $OPTS "$@" > $D/$N.txt 2>&1; echo "emulator: $?"; rm -f $D/$N.dol; grep -v '^T ' $D/$N.txt | tail -${LINES_:-14}; python3 -I tools/checkgame.py $D/$N.txt
