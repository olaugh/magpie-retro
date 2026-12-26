#!/bin/sh
# libc.a, libcurses.a, libtermcap.a and start.o for static SunOS 4 a.out programs:
# NetBSD 1.0's portable sources (1994, BSD licence) + libc/ (ours).
# usage: build-lib.sh NETBSD-1-0-TREE HEADERS OUTPUT-DIR      environment: GCC272, CROSS
set -e
H=$(cd "$(dirname "$0")" && pwd); N=$(cd "$1" && pwd); I=$(cd "$2" && pwd); mkdir -p "$3/o"; O=$(cd "$3" && pwd)
B=$CROSS/bin/sparc-sun-sunos4.1.3
CC="$GCC272/xgcc -B$GCC272/ -B$CROSS/sparc-sun-sunos4.1.3/bin/ -nostdinc -I$I -Usun -Uunix -w -O2 -D__sparc__ -Dsparc"
L=$N/lib/libc
rm -f $O/o/*
$B-as -o $O/start.o $H/libc/start.s
sh $H/libc/stubs.sh | awk -v d=$O/o '/\.global/{ } /^\t\.text/{n++; f=sprintf("%s/s%02d.s",d,n)} {print > f}'
for f in $O/o/s*.s; do $B-as -o ${f%.s}.o $f; done
$CC -c -o $O/o/sunos.o $H/libc/sunos.c
c() { $CC $2 -c -o $O/o/$(basename ${1%.*}).o $1 || { echo "FAILED $1"; exit 1; }; }
for f in $L/stdio/*.c; do case $f in */tmpfile.c|*/tmpnam.c|*/tempnam.c|*/mktemp.c) ;; *) c $f ;; esac; done
for f in atexit atof atoi atol bsearch exit getenv qsort strtod strtol strtoul strtoq strtouq _rand48 srand48 lrand48; do c $L/stdlib/$f.c; done
for f in bcmp memccpy memchr memcmp memset rindex index strcasecmp strcat strcmp strcpy strcspn strdup strlen strncat strncmp strncpy strpbrk strsep strspn strstr strtok; do c $L/string/$f.c; done
for x in bcopy:BCOPY memcpy:MEMCOPY memmove:MEMMOVE; do $CC -D${x#*:} -c -o $O/o/${x%:*}.o $L/string/bcopy.c; done
for n in strchr:index strrchr:rindex; do sed "s/^${n#*:}(/${n%:*}(/" $L/string/${n#*:}.c > $O/o/${n%:*}.c; c $O/o/${n%:*}.c; done
c $L/string/bzero.c; c $L/string/strerror.c -I$L/include
for f in ctype_ errlst getcap signal sigsetops tolower_ toupper_ isctype termios; do c $L/gen/$f.c; done
for f in inet_addr inet_network inet_makeaddr; do [ -f $L/net/$f.c ] && c $L/net/$f.c; done
c $L/arch/sparc/gen/isinf.c; c $L/arch/sparc/gen/isnan.c; c $L/arch/sparc/gen/infinity.c
for f in $L/quad/*.c; do c $f -I$L/quad; done
for x in .div:div:true:sdiv .udiv:div:false:udiv .rem:rem:true:rem .urem:rem:false:urem; do
  IFS=:; set -- $x; unset IFS
  (echo "define(NAME,\`$1')define(OP,\`$2')define(S,\`$3')"; cat $L/arch/sparc/gen/divrem.m4) | m4 > $O/o/$4.S; c $O/o/$4.S "-DLOCORE -I$L/arch/sparc -traditional"
done
for f in mul umul saveregs _setjmp modf fixunsdfsi; do c $L/arch/sparc/gen/$f.S "-DLOCORE -I$L/arch/sparc -traditional"; done
rm -f $O/libc.a; $B-ar rc $O/libc.a $O/o/*.o; $B-ranlib $O/libc.a
mkdir -p $O/c $O/t; keep=$O; 
O=$O/c; mkdir -p $O/o; for f in $N/lib/libcurses/*.c; do c $f "-D_CURSES_PRIVATE -I$N/lib/libcurses"; done; c $H/libc/waddstr.c; $B-ar rc $keep/libcurses.a $O/o/*.o; $B-ranlib $keep/libcurses.a
O=$keep/t; mkdir -p $O/o; for f in $N/lib/libterm/*.c; do c $f "-DCM_N -DCM_GT -DCM_B -DCM_D -I$N/lib/libterm"; done; $B-ar rc $keep/libtermcap.a $O/o/*.o; $B-ranlib $keep/libtermcap.a
ls -l $keep/*.a
