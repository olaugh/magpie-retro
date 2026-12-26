#!/bin/bash
# tools/hd5150.sh SECONDS OUTDIR CARD PROGRAM "SWITCHES" TABLES [VAR=VALUE...]: the game (or its test build) on 86Box's 5150 with a 10 MB hard disk (IBM's Xebec adapter, 306 x 4 x 17), hidden, in
# the background. A small floppy starts FreeDOS, whose shell is C:\MAGPIE\PROGRAM. CARD: cga, hercules, ega, vga. TABLES: the directory with NWL23.pdw .lv8 and CSW24's. Waits until C:\MAGPIE\OUT.TXT ends
# in END; then everything the program wrote is in OUTDIR. LEX="NWL23": only these words. KEEPVM=1 does not end the machine
. "$(dirname "$0")/env.sh"; t=$1; o=$2; card=$3; p=$4; sw=$5; T=$6; shift 6; mkdir -p "$o"; V=$W5150/box/hd$$; mkdir -p $V; U=$(basename $p | tr a-z A-Z); C=$V/c.img; I=$V/a.img
python3 -I - $C <<'PY'
import sys,struct
n=306*4*17; s=17; z=n-17-68; e=304
b=bytearray(n*512); b[446:462]=struct.pack('<BBBBBBBBII',0x80,1,1,0,1,3,17|((e>>8)<<6),e&255,s,z); b[510:512]=b'\x55\xAA'; open(sys.argv[1],'wb').write(b)
PY
D="$C@@8704"; mformat -i "$D" -T 20723 -h 4 -s 17 -H 17 -v MAGPIE :: || exit 1; mmd -i "$D" ::MAGPIE; mcopy -i "$D" $p ::MAGPIE/$U; mcopy -i "$D" "$(dirname $p)/MAGPIE.FNT" ::MAGPIE/
for l in ${LEX:-NWL23 CSW24}; do mcopy -i "$D" $T/$l.pdw ::MAGPIE/$l.PDW && mcopy -i "$D" $T/$l.lv8 ::MAGPIE/$l.LV8 || exit 1; done; for v in "$@"; do echo "$v"; done > $V/r.cfg; mcopy -i "$D" $V/r.cfg ::MAGPIE/ROBOT.CFG
mformat -C -f 360 -B $BOOTSEC -v START -i $I ::; printf 'FILES=8\r\nBUFFERS=4\r\nSHELL=C:\\MAGPIE\\%s %s\r\n' $U "$sw" > $V/config.sys; mcopy -i $I $KERNEL ::KERNEL.SYS; mcopy -i $I $V/config.sys ::CONFIG.SYS
sed "s/^fdd_01_fn.*/fdd_01_fn = a.img/; s/^gfxcard.*/gfxcard = $card/" $P5/tools/86box-5150.cfg > $V/86box.cfg; printf '\n[Storage controllers]\nhdc = st506_xt\n\n[Hard disks]\nhdd_01_parameters = 17, 4, 306, 0, mfm\nhdd_01_fn = c.img\nhdd_01_mfm_channel = 0:0\n' >> $V/86box.cfg
open -g -j -n -a /Applications/86Box.app --args -N -P $V -L $V/log.txt $V/86box.cfg; s=$(date +%s); pid=; while :; do sleep 3; [ -z "$pid" ] && pid=$(pgrep -f "^/Applications/86Box.app/.*$V " | head -1); mcopy -n -o -i "$D" ::MAGPIE/OUT.TXT $V/out.txt 2>/dev/null; tail -c 8 $V/out.txt 2>/dev/null | grep -q END && break
 [ $(( $(date +%s) - s )) -gt $t ] && { echo "hd5150: stopped after $t s" >&2; break; }; done
[ -n "$pid" ] && [ -z "$KEEPVM" ] && { kill $pid; sleep 1; kill -9 $pid 2>/dev/null; }; mcopy -n -o -i "$D" '::MAGPIE/*.TXT' '::MAGPIE/*.LOG' '::MAGPIE/*.RAM' '::MAGPIE/MAGPIE.*' "$o/" 2>/dev/null; cp $C $o/c.img; echo "$(( $(date +%s) - s )) s of the clock on the wall"; cat $o/OUT.TXT
