#!/bin/sh
# Host reference build of Crab 1.3 (not a period build: for tests only).
# usage: build.sh SRCDIR OUTDIR WORDLIST [extra cc flags]
set -e
SRC=$1 OUT=$2 LIST=$3 XF=$4 H=$(cd "$(dirname "$0")" && pwd)
mkdir -p $OUT
F="-std=gnu89 -O2 -w -Wno-error=return-mismatch -Wno-error=incompatible-pointer-types -Wno-error=int-conversion -fwrapv -fno-strict-aliasing -fcommon -fno-builtin -I$H/include -include $H/include/crabhost.h $XF"
rm -rf $OUT/src; cp -R $SRC $OUT/src; SRC=$OUT/src
patch -s -d $SRC -p1 < $H/../../patches/crab/host-01-compdict-sizeof.patch
cc $F -o $OUT/compdict $SRC/dictionary/compdict.c $SRC/dictionary/vgrab.c $H/hostrand.c
cp $LIST $OUT/dict
(cd $OUT && ./compdict dict)          # writes dict.o in the VAX a.out layout
TEXT=$(od -An -tu4 -j4 -N4 $OUT/dict.o | tr -d ' ')
cat > $OUT/dictobj.s <<EOF
.section __TEXT,__const
.globl _dawg
.p2align 3
_dawg: .incbin "$OUT/dict.o", 32, $TEXT
.data
.globl _root
.p2align 3
_root: .incbin "$OUT/dict.o", $((32+TEXT)), 4
EOF
for f in genmove eval checks globals; do cc $F -I$SRC -c -o $OUT/$f.o $SRC/$f.c; done
L=; if [ -f $SRC/leave.c ]; then cc $F -DTHOMAS -I$SRC -c -o $OUT/leave.o $SRC/leave.c; L="-DTHOMAS $OUT/leave.o"; fi
cc -c -o $OUT/dictobj.o $OUT/dictobj.s
cc $F -I$SRC -o $OUT/movetest $H/../../tests/crab/movetest.c $L $OUT/genmove.o $OUT/eval.o $OUT/checks.o $OUT/globals.o $OUT/dictobj.o $H/hostrand.c
