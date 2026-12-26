#!/bin/bash
# one or more pictures by a script of the emulator: tools/shot.sh IMAGE.iso [-sav CARD] script ..; every "s NAME" becomes work/pic/NAME.png
cd "$(dirname "$0")/.."; I=$1; shift; mkdir -p work/pic; a=(); n=(); while [ $# -gt 0 ]; do if [ "$1" = s ]; then a+=(s work/pic/$2.ppm); n+=($2); shift 2; else a+=("$1"); shift; fi; done
perl -e 'alarm shift; exec @ARGV' ${LIMIT:-170} nice build/dolphin/Binaries/gcemu $I "${a[@]}" 2>&1 | tail -${LINES_:-12}; for f in "${n[@]}"; do python3 tools/ppm2png.py work/pic/$f.ppm work/pic/$f.png; done
