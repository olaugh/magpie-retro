#!/bin/sh
# prof.sh N [BLANKS]: where the search's time goes, Gearlynx
cd "$(dirname "$0")"; cl65 -t lynx -C src/trial.cfg -l build/sweep.lst -c -o build/sweep.o src/sweep.s; [ build/prof -nt host/prof.cpp ] || c++ -std=c++17 -O2 -w -o build/prof host/prof.cpp build/g/*.o build/h/lynxdec.o; build/prof build/trial_CSW24.lnx build/CSW24.pos build/sweep.lst "$@" | tail -n +7
