#!/bin/bash
# pictures/*.png: the program itself in the emulator, with the real game of samplepos/game.gcg (CSW24). tools/pictures.sh
cd "$(dirname "$0")/.."; W=${PSPWORK:-/private/tmp/claude-501/psp}; export DATA=$W/data/ LIMIT=${LIMIT:-900}; make -s "$W/build/MAGPIE/EBOOT.PBP" "$W/build/mksav" 2>/dev/null; mkdir -p "$W/sav"
for t in 14 16 18 99; do "$W/build/mksav" samplepos/game.gcg "$W/sav/t$t.sav" $t 0 1 > /dev/null; done; python3 tools/mkcfg.py "$W/sav/light.cfg" lex=1 light=1; python3 tools/mkcfg.py "$W/sav/dark.cfg" lex=1
REV="1:0x4000,2:0x4000,7:0x4000,7.4:0x100,7.6:0x200,7.8:0x200,8:0x200,8.2:0x200,8.4:0x200,8.6:0x200"
# the arrow to 3O and down, then ORDEAL with R held: triangle, circle, down, right, left, square
LAY="1:0x4000,2.0:0x20:.06,2.2:0x20:.06,2.4:0x20:.06,2.6:0x10:.06,2.8:0x10:.06,3.0:0x10:.06,3.2:0x10:.06,3.4:0x10:.06,3.6:0x100:.06,4:0x200:4,4.3:0x1200:.08,4.6:0x2200:.08,4.9:0x240:.08,5.2:0x220:.08,5.5:0x280:.08,5.8:0x8200:.08"
SAV=$W/sav/t16.sav CFG=$W/sav/dark.cfg tools/shot.sh pic1 "$LAY" 1.8:turn,6.8:chord 7 &
SAV=$W/sav/t99.sav CFG=$W/sav/dark.cfg tools/shot.sh pic2 "$REV,9:0x4000,41:0x4000,42:0x1000" 6.8:summary,40:review,43:heat 44 &
SAV=$W/sav/t99.sav CFG=$W/sav/light.cfg tools/shot.sh pic3 "$REV,9:0x4000" 40:review-light 41 &
SAV=$W/sav/t18.sav CFG=$W/sav/light.cfg tools/shot.sh pic4 "1:0x4000,2:0x200:.6,2.2:0x2200:.2,3:0x2000,4:0x8,5:0x2000" 1.8:turn-light,2.9:blank-light,4.6:menu-light 6 & wait
for p in pic1/turn pic1/chord pic2/summary pic2/review pic2/heat pic3/review-light pic4/turn-light pic4/blank-light pic4/menu-light; do python3 tools/crop.py 2 pictures/${p#*/}.png "$W/run/$p.png"; done; ls pictures
