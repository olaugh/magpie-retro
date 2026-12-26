#!/bin/sh
# test/keep.sh LEX CHIP OTHER: $B/keep-LEX.adf, a disk whose program gives memory away until only so many KB are left, as on a machine with less (main.c, keep)
cd "$(dirname "$0")/.."; B=${B:-/private/tmp/claude-501/m68k/am}; W=""; [ $1 = NWL23 ] && W="${COMMON:-$PWD/common}/build/NWL23.wk=NWL23.wk"; echo "MAGPIE KEEP $2 $3" > $B/kss
exec python3 -I ../tools/exe/mkadf.py $B/keep-$1.adf -b $B/boot.bin -n MAGPIE $B/kss=s/startup-sequence $B/MAGPIE=MAGPIE ../engine2/build/$1/$1.d68=$1.d68 ../engine2/build/$1/$1.lv4=$1.lv4 $W
