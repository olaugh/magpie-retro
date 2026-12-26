#!/bin/sh
# builds the two headless emulators, build/gpgx and build/gear
cd "$(dirname "$0")/.." && G=../gxtest && V=$G/vendor/genplusgx && O=build/gpgx.o && K=../tools-dl/sms-gearsystem/src/src && mkdir -p $O build/gs
F="-w -O2 -DLSB_FIRST -DUSE_16BPP_RENDERING -DMAXROMSIZE=33554432 -DHAVE_YM3438_CORE -DHAVE_OPLL_CORE -Itools -Itools/osd -I$G/src -I$V -I$V/m68k -I$V/z80 -I$V/sound -I$V/input_hw -I$V/cart_hw -I$V/cart_hw/svp -I$V/ntsc -I$V/cd_hw"
sed -n '/set(GENPLUSGX_SOURCES/,/^)/p' $G/CMakeLists.txt | grep -oE '(vendor|src)/[^ ]*\.c' | grep -v -E 'megasd|yx5200' | while read f; do o=$O/$(echo $f | tr / _).o; [ $o -nt $G/$f ] || echo "$G/$f $o"; done | xargs -P 2 -L 1 sh -c 'clang '"$F"' -c -o $1 $0'
clang $F -c -o $O/gpgx.o tools/gpgx.c && clang++ -std=c++17 -O2 -w -o build/gpgx tools/run.cpp $O/*.o -lz || exit 1
S="-w -O2 -I$K -Itools -I../tools-dl/sms-gearsystem/src/platforms/shared/dependencies/miniz -DGS_DISABLE_DISASSEMBLER"
(ls $K/*.cpp $K/audio/*.cpp $K/audio/emu2413/*.c ../tools-dl/sms-gearsystem/src/platforms/shared/dependencies/miniz/miniz.c) | while read f; do o=build/gs/$(basename $f).o; [ $o -nt $f ] || echo "$f $o"; done | xargs -P 2 -L 1 sh -c 'case $0 in *.c) clang '"$S"' -c -o $1 $0;; *) clang++ -std=c++17 '"$S"' -c -o $1 $0;; esac'
clang++ -std=c++17 $S -o build/gear tools/run.cpp tools/gear.cpp build/gs/*.o -lz
