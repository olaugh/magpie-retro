#!/bin/bash
# Runs a program as the shell of a 360 KB floppy (FreeDOS's 8086 kernel) on 86Box's IBM PC 5150 of 1982, 8088 at 4.77 MHz, 640 KB:
# tools/run5150.sh CARD SECONDS PROGRAM.EXE [ARGUMENTS]. CARD: cga, hercules, ega. Prints OUT.TXT once its last line is END. Hidden, in the background.
. "$(dirname "$0")/env.sh"; card=$1; t=$2; p=$3; shift 3; K=$ROOT/../tools-dl/freedos8086/k/bin; V=$WORK/v5150$card; mkdir -p $V; I=$V/a.img; rm -f $V/*.txt $I; n=$(basename $p | tr a-z A-Z)
mformat -C -f 360 -B $WORK/fd/fat12.bin -v SCREEN -i $I :: || exit 1; printf 'FILES=12\r\nBUFFERS=4\r\nSHELL=\\%s %s\r\n' $n "$*" > $V/config.sys
mcopy -i $I $K/kernel.sys ::KERNEL.SYS && mcopy -i $I $V/config.sys ::CONFIG.SYS && mcopy -i $I $p ::$n || exit 1
cat > $V/86box.cfg <<C
[General]
confirm_exit = 0
confirm_reset = 0
confirm_save = 0
vid_renderer = qt_software

[Machine]
machine = ibmpc82
cpu_family = 8088
cpu_speed = 4772728
cpu_multi = 1
cpu_use_dynarec = 0
fpu_type = none
mem_size = 640
time_sync = disabled

[Video]
gfxcard = $card

[Input devices]
keyboard_type = keyboard_pc82
mouse_type = none

[Floppy and CD-ROM drives]
fdd_01_type = 525_2dd
fdd_01_fn = a.img
fdd_02_type = none
C
open -g -j -n -a "$BOX86" --args -N -P "$V" -L "$V/log.txt" "$V/86box.cfg"; s=$(date +%s)
while sleep 1; do mcopy -n -o -i $I ::OUT.TXT $V/out.txt 2>/dev/null; tail -c 8 $V/out.txt 2>/dev/null | grep -q END && break; [ $(( $(date +%s) - s )) -gt $t ] && { echo "run5150: no end after $t s"; break; }; done
echo "run5150: $(( $(date +%s) - s )) s" >&2; P=$(pgrep -f "86Box -N -P $V "); [ -n "$P" ] && { kill $P; sleep 1; kill -9 $P 2>/dev/null; }; tr -d '\r' < $V/out.txt
