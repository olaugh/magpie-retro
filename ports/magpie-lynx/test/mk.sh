#!/bin/sh
# test/mk.sh PROGRAM [DICT]...: a test with each emulator (build/g/*.o, build/h/*.o by emu/build.sh), linked with the reference
cd "$(dirname "$0")/.."; p=$1; shift
for D in ${@:-CSW24 NWL23}; do c++ -std=c++17 -O2 -w -o build/${p}_${D}_h test/$p.cpp build/h/*.o build/refall_$D.o & c++ -std=c++17 -O2 -w -o build/${p}_${D}_g test/$p.cpp build/g/*.o build/h/lynxdec.o build/refall_$D.o & done; wait
