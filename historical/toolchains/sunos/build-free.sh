#!/bin/sh
# The free SunOS 4 / SPARC toolchain on this Mac, from sources on GitHub.  Nothing of Sun's is used.
#   build-free.sh fetch     about 60 MB of archives into emulators/src/sunos
#   build-free.sh tools     GNU as/ld 2.16.1 and GCC 2.7.2 for sparc-sun-sunos4.1.3, libraries, sunrun
#   build-free.sh netbsd    NetBSD 10 cross tools and kernel (another 590 MB, long)
# Result: emulators/build/sunos.  GCC and binutils are built in place there; at most 3 jobs, niced.
set -e
H=$(cd "$(dirname "$0")" && pwd); P=$(cd $H/../.. && pwd); S=$P/emulators/src/sunos; T=$P/emulators/build/sunos; mkdir -p $S $T
get() { [ -d $S/$3 ] || { curl -sSL --retry 3 -o $S/$1.tar.gz https://codeload.github.com/$2; mkdir -p $S/$3; tar xzf $S/$1.tar.gz -C $S/$3 --strip 1; }; }
C="-std=gnu89 -w -D_FORTIFY_SOURCE=0 -fno-stack-protector -Wno-error -Wno-implicit-function-declaration -Wno-error=int-conversion -Wno-error=implicit-int -Wno-error=incompatible-function-pointer-types"
case $1 in
fetch)
    get binutils-2_16_1 gnutools/binutils-gdb/tar.gz/refs/tags/binutils-2_16_1 binutils-gdb-binutils-2_16_1
    get mips-gcc-2.7.2 decompals/mips-gcc-2.7.2/tar.gz/refs/heads/main mips-gcc-2.7.2-main
    get netbsd-1-0 NetBSD/src/tar.gz/refs/heads/netbsd-1-0 netbsd-1-0 ;;
tools)
    mkdir -p $T/binutils; cd $T/binutils
    CC=clang CFLAGS="-O1 -fwrapv $C" $S/binutils-gdb-binutils-2_16_1/configure --prefix=$T/cross --target=sparc-sun-sunos4.1.3 --host=i386-apple-darwin --build=i386-apple-darwin --disable-nls --disable-werror --disable-gdb --disable-sim
    nice make -j3 MAKEINFO=true all-binutils all-gas all-ld; make MAKEINFO=true install-binutils install-gas install-ld
    mkdir -p $T/gcc272; cp -R $S/mips-gcc-2.7.2-main/. $T/gcc272; cd $T/gcc272       # a GCC 2.7.2 that builds on ARM Macs; its SPARC part is the FSF's
    ./configure --target=sparc-sun-sunos4.1.3 --prefix=$T/cross --with-gnu-as --with-gnu-ld --host=arm-apple-darwin --build=arm-apple-darwin
    touch c-parse.y; sleep 1; touch c-parse.c c-parse.h cp/parse.c cexp.c bi-parser.c
    nice make -j3 CFLAGS="-O1 -DDARWIN -std=gnu89 -w -Wno-implicit-function-declaration -Wno-int-conversion" xgcc cc1 cpp cccp
    rm -rf $T/inc; sh $H/headers.sh $S/netbsd-1-0 $T/gcc272 $T/inc
    GCC272=$T/gcc272 CROSS=$T/cross sh $H/build-lib.sh $S/netbsd-1-0 $T/inc $T/lib
    clang -O2 -w -o $T/sunrun $H/sunrun/sunrun.c ;;
netbsd)
    get netbsd-10 NetBSD/src/tar.gz/refs/heads/netbsd-10 netbsd-10; cd $S/netbsd-10
    # Apple's headers: zlib must not define fdopen away, and GCC needs <locale> before its own ctype
    sed -i '' '/define fdopen(fd,mode) NULL/d' external/gpl3/binutils/dist/zlib/zutil.h
    grep -q '<sstream>' external/gpl3/gcc/dist/gcc/system.h || sed -i '' 's/^#define GCC_SYSTEM_H/&\
#if defined(__cplusplus) \&\& defined(__APPLE__)\
#include <locale>\
#include <sstream>\
#endif/' external/gpl3/gcc/dist/gcc/system.h
    HOST_CFLAGS="-O -w -Dfdopen=fdopen" HOST_CXXFLAGS="-O -w" nice ./build.sh -U -u -j3 -m sparc -O $T/nb/obj -T $T/nb/tools -D $T/nb/dest -R $T/nb/rel -V MKX11=no tools
    sh $H/guest/build.sh kernel ;;
*) sed -n 2,7p $0 ;;
esac
