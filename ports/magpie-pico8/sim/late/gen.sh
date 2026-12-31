#!/bin/zsh
# gen.sh <parts> <first> <last>: gen.lua for some parts at the same time -> g_<part>.txt
for k in {$2..$3}; do nice ../p8sim ../../p8/build/magpie_nwl.p8 gen.lua pos.txt $1 $k ${K:-10} ${N:-20} > g_$k.txt & done; wait
