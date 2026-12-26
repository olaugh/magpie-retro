#!/bin/sh
# build.sh: the search's trial and the screens, as cartridges (512 KB, CSW24). Tables: build/CSW24.lyw (host/mkcart.cpp)
set -e; cd "$(dirname "$0")"
cl65 -t lynx -C src/trial.cfg -O -m build/trial.map -Ln build/trial.lbl -o build/trial_cc.lnx src/trial.c src/sweep.s; rm -f src/*.o
python3 -I host/mkrom.py build/trial_cc.lnx build/${DICT:-CSW24}.lyw build/trial_${DICT:-CSW24}.lnx
