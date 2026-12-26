#!/bin/sh
# builds the headless Genesis runner (common/tools/gx) from gxtest
cd "$(dirname "$0")/../.." && G=gxtest && V=$G/vendor/genplusgx
# writes to the battery RAM go through gx.cpp, which tells the robot (md_cart.c)
# the core is built here, not taken from gxtest's build: _setjmp, because macOS's setjmp makes two system calls, and it is called for every slice of the 68000
F="-w -DLSB_FIRST -DUSE_16BPP_RENDERING -DHAVE_NO_SPRITE_LIMIT -DMAXROMSIZE=33554432 -DHAVE_YM3438_CORE -DHAVE_OPLL_CORE -Icommon/tools -I$G/src -I$V -I$V/m68k -I$V/z80 -I$V/sound -I$V/input_hw -I$V/cart_hw -I$V/cart_hw/svp -I$V/ntsc -I$V/cd_hw"
O=common/build/gxcore2; mkdir -p $O
sed -n '/set(GENPLUSGX_SOURCES/,/^)/p' $G/CMakeLists.txt | grep -oE '(vendor|src)/[^ ]*\.c' | grep -v -E 'megasd|yx5200' > $O/list
while read f; do o=$O/$(echo $f | tr / _).o; [ $o -nt $G/$f ] || echo "$G/$f $o"; done < $O/list | xargs -P ${JOBS:-8} -L 1 sh -c 'case $0 in */md_cart.c) X="-Dsram_write_byte=gx_sram_byte -Dsram_write_word=gx_sram_word";; *) X=;; esac; clang -O3 -flto $X -include setjmp.h -Dsetjmp=_setjmp -Dlongjmp=_longjmp '"$F"' -c -o $1 $0' || exit 1
clang++ -std=c++17 -O3 -flto $F -I$G/include -I$G/build/_deps/googletest-src/googletest/include -o common/tools/gx common/tools/gx.cpp common/tools/robot.o $G/build/libgxtest.a $O/*.o $G/build/lib/libgtest.a -lz
