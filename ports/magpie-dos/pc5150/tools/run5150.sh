#!/bin/bash
# run5150.sh SECONDS OUTDIR PROGRAM.EXE [FILE...]: makes a bootable 360 KB floppy (FreeDOS 8086 kernel, the program as its shell), boots it in 86Box's
# 5150 (8088 4.77 MHz, 640 KB, 27 Oct 82 BIOS, CGA) hidden and in the background, waits until OUT.TXT ends in END, copies A:\*.OUT and OUT.TXT to OUTDIR, prints OUT.TXT.
# FILESB="file...": a second floppy in drive B. CFG=file: another configuration. HOLD=1: leaves A.IMG in OUTDIR
. "$(dirname "$0")/env.sh"; t=$1; o=$2; p=$3; shift 3; mkdir -p "$o"; V=$W5150/box/vm$$; mkdir -p $V; I=$V/a.img; U=$(basename $p | tr a-z A-Z)
mformat -C -f 360 -B $BOOTSEC -v BENCH -i $I ::
printf 'FILES=8\r\nBUFFERS=4\r\nSHELL=\\%s\r\n' $U > $V/config.sys
mcopy -i $I $KERNEL ::KERNEL.SYS; mcopy -i $I $V/config.sys ::CONFIG.SYS; mcopy -i $I $p ::$U; for f in "$@"; do mcopy -i $I "$f" ::$(basename "$f" | tr a-z A-Z) || exit 1; done
if [ -n "$FILESB" ]; then mformat -C -f 360 -i $V/b.img ::; for f in $FILESB; do mcopy -i $V/b.img $f ::$(basename "$f" | tr a-z A-Z) || exit 1; done; fi
sed "s/^fdd_01_fn.*/fdd_01_fn = a.img/${FILESB:+; s/^fdd_02_type.*/fdd_02_type = 525_2dd@fdd_02_fn = b.img/}" ${CFG:-$P5/tools/86box-5150.cfg} | tr @ '\n' > $V/86box.cfg
open -g -j -n -a /Applications/86Box.app --args -N -P $V -L $V/log.txt $V/86box.cfg
s=$(date +%s); pid=; while :; do sleep 1; [ -z "$pid" ] && pid=$(pgrep -f "^/Applications/86Box.app/.*$V " | head -1)
 mcopy -n -o -i $I ::OUT.TXT $V/out.txt 2>/dev/null; tail -c 8 $V/out.txt 2>/dev/null | grep -q END && break
 [ $(( $(date +%s) - s )) -gt $t ] && { echo "run5150: stopped after $t s" >&2; break; }; done
echo "run5150: $(( $(date +%s) - s )) s wall" >&2; [ -n "$pid" ] && { kill $pid; sleep 1; kill -9 $pid 2>/dev/null; }
mcopy -n -o -i $I '::*.OUT' "$o/" 2>/dev/null; cp $V/out.txt "$o/out.txt" 2>/dev/null; [ -n "$HOLD" ] && cp $I "$o/a.img"; cat "$o/out.txt"
