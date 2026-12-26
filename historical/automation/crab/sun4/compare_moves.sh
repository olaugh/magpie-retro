#!/bin/sh
# The Sun-4 builds on the emulated SPARCstation 5 against the host builds.
# On the machine: compdict writes both dictionaries again (compared there with the cross-built ones), then movetest plays GAMES games a build.
# usage: compare_moves.sh [GAMES] [SEED]
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../.." && pwd); G=${1:-20} S=${2:-1}; W=$(mktemp -d); B=$R/emulators/build/crab/host
set -- "run /crab/web2 - /crab/web2/compdict dict" "run /crab/web2 - /crab/cmp dict.o dict.o.cross" "run /crab/words - /crab/words/compdict dict" "run /crab/words - /crab/cmp dict.o dict.o.cross"
for n in web2 words thomas-before thomas-after; do set -- "$@" "run /crab - /crab/$n/movetest $G $S ui"; done
sh $H/image.sh $W/i.img "$@" > $W/image.log 2>&1 || { cat $W/image.log; exit 1; }
nice qemu-system-sparc -machine SS-5 -m 128 -nographic -monitor none -nic none -no-reboot -kernel $R/emulators/build/sunos/netbsd-MUSEUM \
  -drive if=none,id=r,format=raw,file=$W/i.img -device scsi-hd,scsi-id=3,drive=r </dev/null > $W/console.txt 2>/dev/null
tr -d '\r' < $W/console.txt > $W/c.txt; grep 'identical,\|differ at\|edges\|cannot open\|signal [1-9]' $W/c.txt
k=4                                   # the movetest runs are jobs 5 to 8
for n in web2 words thomas-before thomas-after; do
    k=$((k+1)); awk -v k=$k '/^END /{p=0} p{print} /^BEGIN /{p=(++c==k)}' $W/c.txt | grep -v 'average final' > $W/$n.sun
    $B/$n/movetest $G $S ui 2>/dev/null > $W/$n.host
    echo "$n positions $(grep -c '^g.* t' $W/$n.sun) $(cmp -s $W/$n.sun $W/$n.host && echo 'moves identical' || echo 'MOVES DIFFER')"
done
[ -n "$KEEP" ] && cp $W/c.txt "$KEEP"; rm -rf $W
