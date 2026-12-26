#!/bin/bash
# vtest on every card, in DOSBox-X without a window: test/run.sh [OUTDIR]. The pictures go to OUTDIR/*.png. 32: the DJGPP program, 16: the 8086 one
cd "$(dirname "$0")/.."; . tools/env.sh; O=${1:-$WORK/out}; mkdir -p $O; rc=0
one() { d=$O/$1; mkdir -p $d; rm -f $d/*.OUT $d/*.RAW; cp $WORK/c/VTEST32.EXE $WORK/c/VTEST16.EXE $CWSDPMI $d/; tools/dosbox.sh $d $2 ${4:-60} "$3"; tr -d '\r' < $d/TEST.OUT | sed "s/^/$1: /"; grep -q PASSED $d/TEST.OUT || rc=1; }
one 32cga cga "VTEST32.EXE 01"; one 32herc hercules "VTEST32.EXE 2"; one 32ega ega "VTEST32.EXE 013"; one 32vga svga_s3 "VTEST32.EXE 0134567"; one 32bank svga_s3 "VTEST32.EXE 567 b"
one 16cga cga "VTEST16.EXE 01"; one 16herc hercules "VTEST16.EXE 2"; one 16ega ega "VTEST16.EXE 013"; one 16vga vgaonly "VTEST16.EXE 0134"
for d in 32cga 32herc 32ega 32vga 16ega; do mkdir -p $O/png/$d; python3 -I tools/raw2png.py $O/png/$d $O/$d/*.RAW; done; [ $rc = 0 ] && echo ALL PASSED || echo SOME FAILED; exit $rc
