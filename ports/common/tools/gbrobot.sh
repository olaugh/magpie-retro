#!/bin/zsh
# gbrobot.sh dmg|cgb GAMES SEED: whole games on the Game Boy ROM. CUT=n TEAR=n JUNK=n: power cuts, see robotcut.h. STACK=$DDC0: how much of the stack's room was never used
cd "$(dirname "$0")/.."; T=; [[ -n $PIC ]] || { T=$(mktemp -d); export PIC=$T/; }; export BOOT=../tools-dl/sameboy/build/bin/BootROMs; tools/gbsym.sh
tools/gbx ../magpie-gameboy/play/build/magpie.gb $1 f $((400+$3*7)) R build/gb.sym build/NWL23.gen.lex build/NWL23.gen.lvs $2 $3; r=$?
if [[ -e ${PIC}mid.ppm ]]; then python3 -I tools/histcheck.py ${PIC}mid.ppm || r=1; fi; exit $r
