#!/bin/bash
# The saves: a game is begun and settings are changed with the buttons, the power goes off (the emulator ends; only the save memory's file stays), and the next start must have both. Then the newer copy is damaged, as if the
# power had gone while it was written: the older one must do. Then both: the program must start as new. tools/savetest.sh [-4]
cd "$(dirname "$0")/.."; W=work/savetest; mkdir -p $W; rm -f $W/*; I=build/MAGPIE.z64; ok=0; bad=0; M=$1
run() { tools/run.sh $I $M -novk -q -sav $W/s.sav -sym build/magpie.sym "$@"; }
say() { if [ "$2" = "$3" ]; then ok=$((ok + 1)); echo "ok   $1"; else bad=$((bad + 1)); echo "BAD  $1"; fi; }
val() { grep "^$2:" $W/$1; }
OPTIONS="k start 5 f 20 k down 4 k down 4 k down 4 k down 4 k down 4 k down 4 k a 4 f 20"
run f 300 k start 5 f 150 $OPTIONS k a 4 f 10 k down 4 k down 4 k down 4 k a 4 f 10 k b 4 f 20 k r+a 4 f 40 r opt 12 r G 60 > $W/1.txt
cp $W/s.sav $W/keep.sav
run f 300 r opt 12 > $W/2.txt; say "settings after power off" "$(val 1.txt opt)" "$(val 2.txt opt)"
run f 300 k start 5 f 60 r G 60 > $W/3.txt; say "the game after power off" "$(val 1.txt G | cut -c1-500)" "$(val 3.txt G | cut -c1-500)"
[ "$(val 1.txt G | tr -d ' 0')" != "G:" ] || { bad=$((bad + 1)); echo "BAD  there was no game"; }
harm() { python3 - "$W/s.sav" "$1" <<'P'
import sys, struct
f, which = sys.argv[1:]; d = bytearray(open(f, 'rb').read())
for at, room in ((0, 128), (0x200, 3072), (0x1A00, 7168)):
    n = [struct.unpack('>H', d[at + i * room + 10:at + i * room + 12])[0] if d[at + i * room:at + i * room + 3] == b'MAG' else -1 for i in (0, 1)]
    for i in (0, 1):
        if n[i] >= 0 and (which == 'both' or n[i] == max(n)): d[at + i * room + 30] ^= 0x41; print('damaged: %04x copy %d (%d of %s)' % (at, i, n[i], n))
open(f, 'wb').write(d)
P
}
run f 300 k start 5 f 60 k start 5 f 20 k down 4 k a 4 f 60 r G 60 > $W/4.txt; cp $W/s.sav $W/two.sav; harm newer
run f 300 r opt 12 k start 5 f 60 r G 60 > $W/5.txt; n=$(val 5.txt G | tr -d ' 0'); [ "$n" != "G:" ] && [ -n "$n" ] && a=1 || a=0; say "the older copy does when the newer is damaged" $a 1
cp $W/two.sav $W/s.sav; harm both; run f 300 r opt 12 r G 60 > $W/6.txt; say "both damaged: starts as new" "$(val 6.txt G | tr -d ' 0')" "G:"
say "no crash" "$(cat $W/*.txt | grep -c 'EXCEPTION\|signal')" 0; echo "$ok ok, $bad bad"; [ $bad = 0 ]
