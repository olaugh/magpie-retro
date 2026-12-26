#!/bin/sh
# Disk image for the emulated SPARCstation 5 with the Sun-4 builds of Crab.
# usage: image.sh IMAGE JOB...     each JOB is one line of the guest's /etc/jobs (toolchains/sunos/guest/init.c)
# Needs engines/crab/sun4/build.sh for the four builds, and toolchains/sunos/build-free.sh netbsd.
set -e
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../.." && pwd); export T=$R/emulators/build/sunos SUN4=$R/emulators/build/crab/sun4/lib
I=$1; shift; D=$(mktemp -d); trap 'rm -rf "$D"' EXIT; mkdir -p $D/etc $D/crab; echo rw > $D/etc/jobs
for j in "$@"; do echo "$j" >> $D/etc/jobs; done
for n in web2 words thomas-before thomas-after; do B=$R/emulators/build/crab/sun4/$n; mkdir -p $D/crab/$n; cp $B/crab $B/movetest $B/dictionary/compdict $B/dictionary/dict $D/crab/$n/; cp $B/dictionary/dict.o $D/crab/$n/dict.o.cross; done
rm -f $D/crab/thomas-*/dict* $D/crab/thomas-*/compdict
(cd $D/crab && $R/engines/crab/sun4/bin/cc -O -o cmp $H/cmp.c 2>/dev/null; rm -f cmp.o)
sh $R/toolchains/sunos/guest/build.sh root $D "$I"
