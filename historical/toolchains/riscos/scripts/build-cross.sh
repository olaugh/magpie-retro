#!/bin/sh
# Builds the cross compiler that engines/toal/riscos/build.sh uses: binutils 2.24 and GCC 4.7.4, C only, with
# the GCCSDK patches, for the target arm-unknown-riscos. Run it on macOS with the command line tools, git,
# and gmp, mpfr, libmpc and libtool from Homebrew (libtool only for its newer config.sub and config.guess).
#
#   build-cross.sh [DIR]     DIR is where src, build and cross go; without it, toolchains/riscos itself
#
# All sources come from GitHub:
#   https://github.com/bminor/binutils-gdb   tag binutils-2_24          commit 237df3fa4a1d939e6fd1af0c3e5029a25a137310
#   https://github.com/gcc-mirror/gcc        tag releases/gcc-4.7.4     commit 4d1f511d7f2f312d25d8a343e5d23976fba5d03e
#   https://github.com/riscos-dot-info/gccsdk                           commit 212d4567f007e7d30f4af3d6e1919a3d8a115b1c
# patches/ holds what this project changed on top of GCCSDK's patches:
#   gcc-4.7.4-macos.diff          libcpp/configure: the RISC OS line, which autoconf would have put there (not installed here);
#                                 recog.h, expr.c: generator functions without a prototype, as calls through a "..." type go wrong on arm64;
#                                 arm.c, arm.md: longer pattern buffers; arm.c: a test for an unsigned frame size made safe;
#                                 riscos.c: two host headers first; config.host: no Darwin host hooks, which are not there for arm64
#   binutils-2.24-makefile.diff   ld/Makefile.in: the rule for armelf_riscos, which automake would have made
set -e
T=$(cd "$(dirname "$0")/.." && pwd); D=${1:-$T}; mkdir -p "$D"; D=$(cd "$D" && pwd)
S=$D/src; B=$D/build; P=$D/cross; J=${JOBS:-4}
export PATH="$P/bin:$PATH" LC_ALL=C
[ -e "$P/bin/arm-unknown-riscos-gcc" ] && { echo "$P is there already"; exit 0; }
mkdir -p "$S" "$B" "$P"
get() { # file, sha-256, url
  [ -e "$S/$1" ] || curl -fL -o "$S/$1" "$3"
  # GitHub makes these archives when asked and may pack them differently one day: then compare the commit instead
  echo "$2  $S/$1" | shasum -a 256 -c - || echo "warning: $1 is packed differently from the one used here"
}
get binutils-2_24.tar.gz 076804a1677de778ed2234945cb2c0aa9fa9aa45c614adb90bfd8826e7d0a79a https://github.com/bminor/binutils-gdb/archive/refs/tags/binutils-2_24.tar.gz
get gcc-4.7.4.tar.gz 251f9e9a93706e47e2f03b2c0a9b272eb8137a2f8b564f558b8d6385e23d598a https://github.com/gcc-mirror/gcc/archive/refs/tags/releases/gcc-4.7.4.tar.gz
if [ ! -d "$S/gccsdk" ]; then
  git clone -q https://github.com/riscos-dot-info/gccsdk "$S/gccsdk"
  git -C "$S/gccsdk" checkout -q 212d4567f007e7d30f4af3d6e1919a3d8a115b1c
fi
K=$S/gccsdk/gcc4/recipe
unpack() { # directory, archive, own patch
  [ -d "$S/$1" ] && return
  mkdir "$S/$1.new"
  tar xzf "$S/$2" -C "$S/$1.new" --strip-components 1
  for p in "$K/patches/$1"/*.p; do (cd "$S/$1.new"; patch -s -p0 --no-backup-if-mismatch < "$p"); done
  cp -R "$K/files/$1/." "$S/$1.new/"
  (cd "$S/$1.new"; patch -s -p1 --no-backup-if-mismatch < "$T/patches/$3")
  L=$(dirname "$(find -L /opt/homebrew/opt/libtool /usr/local/opt/libtool -name config.sub 2>/dev/null | head -1)")
  cp "$L/config.sub" "$L/config.guess" "$S/$1.new/"
  mv "$S/$1.new" "$S/$1"
}
unpack binutils binutils-2_24.tar.gz binutils-2.24-makefile.diff
unpack gcc gcc-4.7.4.tar.gz gcc-4.7.4-macos.diff

W="-w -Wno-error=implicit-function-declaration -Wno-error=implicit-int -Wno-error=int-conversion -Wno-error=incompatible-function-pointer-types -Wno-error=return-type"
SYS="--build=aarch64-apple-darwin --host=aarch64-apple-darwin --target=arm-unknown-riscos --prefix=$P"
NO="AUTOCONF=true AUTOMAKE=true ACLOCAL=true AUTOHEADER=true AUTOGEN=true MAKEINFO=true"
export CC=clang CXX=clang++
mkdir -p "$B/binutils" "$B/gcc"
cd "$B/binutils"
CFLAGS="-O1 -std=gnu89 $W" "$S/binutils/configure" $SYS --disable-nls --disable-werror --disable-gdb --disable-sim \
  --disable-libdecnumber --disable-readline --disable-shared > conf.log 2>&1
nice make -j$J $NO > make.log 2>&1
make $NO install > inst.log 2>&1

H=/opt/homebrew/opt
mkdir -p "$P/arm-unknown-riscos"
cp -R "$K/files/gcc/libunixlib/include" "$P/arm-unknown-riscos/"
mkdir -p "$P/arm-unknown-riscos/include/unixlib"
echo "/* made by the C library's build, which is not done here */" > "$P/arm-unknown-riscos/include/unixlib/stubs.h"
cd "$B/gcc"
CFLAGS="-O1 -std=gnu89 $W -fbracket-depth=4096" "$S/gcc/configure" $SYS --with-gmp=$H/gmp --with-mpfr=$H/mpfr --with-mpc=$H/libmpc \
  --enable-languages=c --disable-nls --disable-lto --disable-shared --disable-libssp --disable-libquadmath --disable-libgomp \
  --disable-libmudflap --without-headers --enable-checking=release --disable-werror --without-ppl --without-cloog > conf.log 2>&1
nice make -j$J $NO CFLAGS_FOR_TARGET=-O2 all-gcc > make.log 2>&1
nice make -j$J $NO CFLAGS_FOR_TARGET=-O2 all-target-libgcc > libgcc.log 2>&1
make $NO CFLAGS_FOR_TARGET=-O2 install-gcc install-target-libgcc > inst.log 2>&1
echo "done: $P/bin/arm-unknown-riscos-gcc"
