#!/bin/bash
# Whole games by the buttons alone (psp/robot.c), four runs side by side: tools/robot.sh [GAMES [FIRST SEED]]. Two with each word list; heap of 20 MB, less than a PSP-1000 has
cd "$(dirname "$0")/.."; W=${PSPWORK:-/private/tmp/claude-501/psp}; make -s "$W/build/robot/EBOOT.PBP" 2>&1 | grep -i error && exit 1; python3 tools/mkcfg.py "$W/csw.cfg" lex=1
for i in 0 1 2 3; do n=robot$i; mkdir -p "$W/run/$n/PSP/GAME/MAGPIE"; echo "$((${2:-1} + i)) ${1:-3}" > "$W/run/$n/PSP/GAME/MAGPIE/ROBOT.TXT"; ( [ $i -gt 1 ] && export CFG="$W/csw.cfg"; export LIMIT=${LIMIT:-280} LINES_=40; [ -n "$MODEL" ] || export MODEL= CPU=jit; PROGRAM=robot tools/shot.sh $n "" "" 6000 > "$W/logs/$n.txt" ) & done; wait; cat "$W"/logs/robot[0-3].txt
