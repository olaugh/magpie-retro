#!/bin/sh
# test/tblob.sh DICT: builds build/tblob_DICT_h and _g
cd "$(dirname "$0")/.."; D=$1; for f in src/eng src/res host/hw; do cc -O2 -w -DHOST -DDICT_$D -c -o build/h_$(basename $f)_$D.o $f.c; done
c++ -std=c++17 -O2 -w -o build/tblob_${D}_h test/tblob.cpp build/h_*_$D.o build/h/*.o build/refall_$D.o & c++ -std=c++17 -O2 -w -o build/tblob_${D}_g test/tblob.cpp build/h_*_$D.o build/g/*.o build/h/lynxdec.o build/refall_$D.o & wait
