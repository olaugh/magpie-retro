#!/bin/bash
# tools/fd5150.sh SECONDS OUTDIR CARD PROGRAM "SWITCHES" TWO.IMG ONE.IMG [VAR=VALUE...]: the test build on 86Box's 5150 from a pair of the floppies tools/mkdist.sh makes (disk 1 ONE.IMG in A, disk 2 in B), with MAGPIE.EXE replaced by PROGRAM
. "$(dirname "$0")/env.sh"; t=$1; o=$2; card=$3; p=$4; sw=$5; mkdir -p "$o"; V=$W5150/box/fd$$; mkdir -p $V; I=$V/a.img; cp $7 $I; cp $6 $V/b.img; shift 7
mdel -i $I ::MAGPIE.EXE; mcopy -i $I $p ::ROBOT.EXE || exit 1; for v in "$@"; do echo "$v"; done > $V/r.cfg; mcopy -i $I $V/r.cfg ::ROBOT.CFG; mtype -i $I ::CONFIG.SYS | tr -d '\r' | sed "s|^SHELL.*|SHELL=\\\\ROBOT.EXE $sw|; s/$/$(printf '\r')/" > $V/config.sys; mcopy -o -i $I $V/config.sys ::CONFIG.SYS
sed "s/^fdd_01_fn.*/fdd_01_fn = a.img/; s/^fdd_02_type.*/fdd_02_type = 525_2dd@fdd_02_fn = b.img/; s/^gfxcard.*/gfxcard = $card/" $P5/tools/86box-5150.cfg | tr @ '\n' > $V/86box.cfg
open -g -j -n -a /Applications/86Box.app --args -N -P $V -L $V/log.txt $V/86box.cfg; s=$(date +%s); pid=; while :; do sleep 3; [ -z "$pid" ] && pid=$(pgrep -f "^/Applications/86Box.app/.*$V " | head -1); mcopy -n -o -i $I ::OUT.TXT $V/out.txt 2>/dev/null; tail -c 8 $V/out.txt 2>/dev/null | grep -q END && break
 [ $(( $(date +%s) - s )) -gt $t ] && { echo "fd5150: stopped after $t s" >&2; break; }; done
[ -n "$pid" ] && { kill $pid; sleep 1; kill -9 $pid 2>/dev/null; }; mcopy -n -o -i $I '::*.TXT' '::*.LOG' '::*.RAM' '::MAGPIE.*' "$o/" 2>/dev/null; cat $o/OUT.TXT
