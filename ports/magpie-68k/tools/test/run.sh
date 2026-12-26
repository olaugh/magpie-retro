#!/bin/sh
# test/run.sh OUT B: every proof run, two at a time (about three minutes); pictures, as the monitor shows them, to OUT. Fails if anything did
K=$(cd "$(dirname "$0")/.." && pwd); mkdir -p $1; O=$(cd $1 && pwd); B=$(cd $2 && pwd); bad=0; export K B
$B/ref 1500 | grep ^kind > $O/ref.txt
one() { d=$O/$1; mkdir -p $d; shift; (cd $d && rm -f *.png && "$@" > log.txt 2>&1; echo "exit $?" >> log.txt); }
one st_mono sh $K/run.sh st $K/test/st_mono.txt --memsize 1 --monitor mono --disk-a $B/st/test.st &
ROM=etos192us.img one st_60hz sh $K/run.sh st $K/test/st_color.txt --memsize 1 --monitor rgb --disk-a $B/st/test.st & wait
ROM=etos192uk.img one st_50hz sh $K/run.sh st $K/test/st_color.txt --memsize 1 --monitor rgb --disk-a $B/st/test.st & 
one amiga_pal sh $K/run.sh amiga $K/test/amiga.txt --chip 1024 --slow 1024 --df0 $B/amiga/test.adf & wait
one amiga_ntsc sh $K/run.sh amiga $K/test/amiga.txt --ntsc --chip 1024 --slow 1024 --df0 $B/amiga/test.adf
for d in st_mono st_60hz st_50hz amiga_pal amiga_ntsc; do
  if grep -q "^exit 0" $O/$d/log.txt && grep "^kind" $O/$d/log.txt | cmp -s - $O/ref.txt && grep -q "loaded 500000 .* crc 0074a16b" $O/$d/log.txt && ! grep -q GUARD $O/$d/log.txt; then echo "$d: good"; else echo "$d: FAILED, see $O/$d/log.txt"; bad=1; fi; done
exit $bad
