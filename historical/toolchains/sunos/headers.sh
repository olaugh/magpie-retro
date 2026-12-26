#!/bin/sh
# Make a header directory for the period cross compiler: NetBSD 1.0's headers
# (October 1994, BSD licence) without the prototypes SunOS 4's headers did not have.
# usage: headers.sh NETBSD-1-0-TREE GCC-BUILD-TREE OUTPUT-DIR
set -e
N=$1 G=$2 I=$3
mkdir -p "$I/sys" "$I/net" "$I/netinet" "$I/machine"
cp -R "$N/include/." "$I/"
cp "$N"/sys/sys/*.h "$I/sys/"; cp "$N"/sys/net/*.h "$I/net/"; cp "$N"/sys/netinet/*.h "$I/netinet/"
cp "$N"/sys/arch/sparc/include/*.h "$I/machine/"
for h in errno signal fcntl syslog termios; do cp "$N/sys/sys/$h.h" "$I/$h.h"; done
cp "$N/lib/libcurses/curses.h" "$I/"
for h in stdarg va-sparc; do cp "$G/ginclude/$h.h" "$I/"; done
cp "$I/machine/float.h" "$I/"
rm -f "$I/varargs.h" "$I/malloc.h"
sed -i.bak '/[sl]rand48/d' "$I/stdlib.h"
sed -i.bak -e '/bcopy __P/d' -e '/bzero __P/d' "$I/string.h"
sed -i.bak '/sys_errlist/d' "$I/stdio.h"
# waddstr as a function: critique.h declares it again
sed -i.bak '/define[[:space:]]*waddstr/d' "$I/curses.h"
rm -f "$I"/*.bak
# these are declared again in the old style by proto.h and critique.h
sed -i.bak -e '/[^p]getpid[[:space:]]/d' -e '/usleep/d' "$I/unistd.h"
sed -i.bak '/[[:space:]]idlok[[:space:]]/d' "$I/curses.h"
rm -f "$I"/*.bak
