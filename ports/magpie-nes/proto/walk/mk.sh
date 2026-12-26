#!/bin/zsh
cd /private/tmp/claude-501/nes; ca65 -l k/k.lst -g -o k/k.o k/k.s && ld65 -C k/k.cfg -Ln k/k.lbl -o k/k.bin k/k.o || exit 1
K=$(awk '/ \.hitf$/{print "0x"$2}' k/k.lbl); C=/Users/john/sources/dec24-consoles/common; cc -O2 -c -w n5.c -o n5.o; cc -O2 -DHOST -w -DKHIT=$K -Ik/src -Ik -Ip51/host -I$C -DDAWG -DLEAVES4 -DPRES=2700u -DDICT_CSW24 -o t/kb k/pos.c p51/host/stub.c k/src/engine86.c $C/game.c n5.o && NW=h/CSW24.nw KBIN=k/k.bin t/kb check t/CSW24.dwg $C/build/CSW24.gen.lvs $1 $2 t/CSW24.pl
