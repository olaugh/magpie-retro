#!/bin/sh
# src/screen.sh: the screens' cartridge and pictures
set -e; cd "$(dirname "$0")/.."; sed -e "s/size = \$1DF0/size = \$9E00/" src/trial.cfg > build/screen.cfg
printf '.segment "LOWCODE"\n nop\n' > build/low.s
cc65 -t lynx -O -I ../samplepos -I ../common -o build/tf.s ../common/tilefont.c; cc65 -t lynx -Oi -I ../samplepos -o build/screen.s src/screen.c
cl65 -t lynx -C build/screen.cfg -m build/screen.map -o build/screen_cc.lnx build/screen.s build/tf.s build/low.s
python3 -I host/mkrom.py build/screen_cc.lnx build/CSW24.lyw build/screen.lnx
