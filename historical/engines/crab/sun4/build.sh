#!/bin/sh
# Crab for the Sun-4: SunOS 4 a.out for SPARC, from the unchanged sources with their own unchanged makefiles (-DSUN4).
# usage: build.sh NAME       NAME = web2 | words | thomas-before | thomas-after
# Needs toolchains/sunos/build-free.sh fetch + tools, and the 4.3BSD tape (automation/crab/vax/setup.sh) for its curses.
# Result: emulators/build/crab/sun4/NAME/{crab,movetest,dictionary/dict.o,dictionary/compdict}
set -e
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../.." && pwd); export T=$R/emulators/build/sunos SUN4=$R/emulators/build/crab/sun4/lib
N=$1; O=$R/emulators/build/crab/sun4/$N; X=$T/cross/sparc-sun-sunos4.1.3/bin
case $N in web2|words) S=src-1.3 W=$N D=;; thomas-before) S=thomas-1989 W=web2 D=-DBEFOREFIX;; thomas-after) S=thomas-1989 W=web2 D=;; *) sed -n 2,5p $0; exit 1;; esac
if [ ! -f $SUN4/libcurses.a ]; then
    mkdir -p $SUN4/o $SUN4/include; Z=$SUN4/bsd; mkdir -p $Z
    python3 $R/automation/crab/vax/mktap.py extract $R/disk-images/crab/vax43/43.tap $Z/file
    tar xf $Z/file6 -C $Z usr.lib/libcurses usr.lib/libtermlib lib/libc/compat-4.1/rand.c; rm $Z/file[0-9]     # /usr/src of 4.3BSD
    cp $H/include/*.h $Z/usr.lib/libcurses/curses.h $SUN4/include/; cp $H/lib/printw.c $SUN4/o/
    printf '#define WORD 1\n#define N_GSYM 0x20\n' | sed 1d > $SUN4/include/stab.h
    cd $SUN4/o; C="$H/bin/cc -O -I$Z/usr.lib/libcurses"
    for f in $Z/usr.lib/libcurses/*.c; do case $f in */printw.c|*/mvprintw.c|*/mvscanw.c|*/scanw.c|*/test.c|*/fullname.c) ;; *) $C -c $f;; esac; done
    K= $C -c printw.c; $X/ar rc ../libcurses.a *.o; $X/ranlib ../libcurses.a; rm *.o
    for f in termcap tgoto tputs; do $C -DCM_N -DCM_GT -DCM_B -DCM_D -c $Z/usr.lib/libtermlib/$f.c; done
    $X/ar rc ../libtermlib.a *.o; $X/ranlib ../libtermlib.a; rm *.o
    $C -c $Z/lib/libc/compat-4.1/rand.c; K= $C -c $H/lib/compat.c; $X/as -o setjmp.o $H/lib/setjmp.s
    $X/ar rc ../libcrab.a *.o; $X/ranlib ../libcrab.a
fi
rm -rf $O; mkdir -p $O; cp -R $H/../$S/. $O/; cd $O; cp $H/../dictionaries/$W-2to15.txt dictionary/dict; cp $R/tests/crab/movetest.c .
export PATH=$H/bin:$PATH
make CC="cc $D" crab       # not in CFLAGS: that would take -DSUN4 away from the dictionary makefile
L=; [ -f leave.o ] && L="-DTHOMAS leave.o"
cc -O $L -o movetest movetest.c genmove.o eval.o checks.o globals.o dictionary/dict.o
ls -l crab movetest dictionary/dict.o; cat dictionary/dawgstats
