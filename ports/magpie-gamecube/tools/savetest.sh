#!/bin/bash
# The memory card. Settings are changed and a game is begun with the buttons, the power goes off (the emulator ends; only the card's file stays), and the next start must have both. Then the newer copy is damaged, then both; no card; a full one;
# one that was never formatted; one with broken books; one whose newer books are broken; one with somebody else's game; the card pulled out and changed is left to DESIGN.md; and the power goes off at many moments while the card is written. tools/savetest.sh
cd "$(dirname "$0")/.."; make -s build/magpie.iso 2>&1 | grep error; W=work/savetest; rm -rf $W; mkdir -p $W; I=build/magpie.iso; ok=0; bad=0; E=build/dolphin/Binaries/gcemu
ad() { awk -v n=$1 '$NF==n{print $1}' build/magpie.sym; }; aG=$(ad G); aO=$(ad opt); aS=$(ad store_state)
run() { D=$1; shift; s="-sav $W/$D.USA.raw"; [ $D = none ] && s=; perl -e 'alarm 100; exec @ARGV' nice $E $I $s -user $W/user$D -v ${VID:-null} "$@" 2>&1; rm -rf $W/user$D; }
O="m opt $aO 28"; M="m G $aG 420"; P="m store_state $aS 1"
say() { if [ "$2" = "$3" ]; then ok=$((ok + 1)); echo "ok   $1"; else bad=$((bad + 1)); echo "BAD  $1: $(echo "$2" | cut -c1-90) / $(echo "$3" | cut -c1-90)"; fi; }
val() { grep "^$2:" $W/$1; }; game() { n=$(val $1 G | tr -d ' 0'); [ "$n" != "G:" ] && [ -n "$n" ] && echo 1 || echo 0; }
card() { python3 tools/mkcard.py $W/$1.USA.raw "$2" $3; }; dn() { for ((i = 0; i < $1; i++)); do printf 'k down 4 '; done; }
card a empty; run a f 300 $O $(dn 6) k a 4 f 20 k a 4 f 60 $(dn 3) k a 4 f 60 k b 4 f 20 $(for i in 1 2 3 4 5 6; do echo k up 4; done) k start 5 f 300 $O $M $P > $W/1.txt
say "settings were changed (light, vowels first)" "$([ "$(grep '^opt' $W/1.txt | sort -u | wc -l)" -eq 2 ] && echo yes)" yes; sed -i '' 1,/^opt:/d $W/1.txt
run a f 300 $O $P > $W/2.txt; say "settings after power off" "$(val 1.txt opt)" "$(val 2.txt opt)"
run a f 300 k start 5 f 200 $M > $W/3.txt; say "the game after power off" "$(val 1.txt G)" "$(val 3.txt G)"; say "there was a game" $(game 1.txt) 1
harm() { python3 -I - "$1" "$2" <<'Y'
import sys, struct
f, which = sys.argv[1:]; d = bytearray(open(f, 'rb').read()); A = d.index(b'MAGPIE\0', 5 * 8192)
for q in (1, 3):
    n = [struct.unpack('>H', d[A + (q + i) * 8192 + 10:A + (q + i) * 8192 + 12])[0] if d[A + (q + i) * 8192:A + (q + i) * 8192 + 3] == b'MAG' else -1 for i in (0, 1)]
    for i in (0, 1):
        if n[i] >= 0 and (which == 'both' or n[i] == max(n)): d[A + (q + i) * 8192 + 300] ^= 0x41
open(f, 'wb').write(d)
Y
}
cp $W/a.USA.raw $W/b.USA.raw; harm $W/b.USA.raw newer; run b f 300 $O k start 5 f 200 $M $P > $W/5.txt; say "the older copy does when the newer is damaged" "$(val 5.txt opt)" "$(val 2.txt opt)"
cp $W/a.USA.raw $W/c.USA.raw; harm $W/c.USA.raw both; run c f 300 $O $M $P > $W/6.txt; say "both damaged: starts as new" "$(game 6.txt)" 0; say "both damaged: the card is still good" "$(val 6.txt store_state)" "store_state: 00"
play="f 300 k start 5 f 200 $M $P"; run none $play > $W/none.txt; say "no card: a game can be played" "$(game none.txt)" 1; say "no card: known as such" "$(val none.txt store_state)" "store_state: 01"
for k in full:04 blank:05 damaged:02; do n=${k%:*}; card $n $n; cp $W/$n.USA.raw $W/$n.before; run $n $play > $W/$n.txt; say "$n card: a game can be played" "$(game $n.txt)" 1; say "$n card: known as such" "$(val $n.txt store_state)" "store_state: ${k#*:}"; cmp -s $W/$n.USA.raw $W/$n.before && x=1 || x=0; say "$n card: not a byte was changed" $x 1; done
for k in others half; do card $k $k work/turn.sav; run $k $play > $W/$k.txt; say "$k: saved" "$(val $k.txt store_state)" "store_state: 00"; python3 -I - $W/$k.USA.raw <<'Y' && x=1 || x=0
import sys, struct; d = open(sys.argv[1], 'rb').read()
def ok(b, a, z): w = struct.unpack('>%dH' % (len(b) // 2), b); s = sum(w[a:z]) & 0xffff; t = sum(0xffff ^ x for x in w[a:z]) & 0xffff; return (0 if s == 0xffff else s, 0 if t == 0xffff else t)
D = [d[8192 * i:8192 * (i + 1)] for i in (1, 2)]; T = [d[8192 * i:8192 * (i + 1)] for i in (3, 4)]; r = all(ok(x, 0, 4094) == struct.unpack('>HH', x[-4:]) for x in D) and all(ok(x, 2, 4096) == struct.unpack('>HH', x[:4]) for x in T) if 'half' not in sys.argv[1] else True
sys.exit(not (r and d[5 * 8192:12 * 8192] == b'\x77' * (7 * 8192) and any(x[:6] == b'GXXE01' for x in D) and any(b'MAGP00' in x for x in D)))
Y
say "$k: the other game is untouched and stands in the books" $x 1; done
# the power goes at 40 moments while the settings and the game are written: at the next start each must be there, old or new
pow() { cp $W/a.USA.raw $W/p$1.USA.raw; run p$1 f 300 k start 5 f 200 k start 5 f 10 $(dn 6) k a 4 f 10 $(for ((q = 0; q < $1 / 10; q++)); do echo k a 4 f 30; done) d a f $(($1 % 10 + 1)) > /dev/null; cp $W/p$1.USA.raw $W/p$1.cut; run p$1 f 300 $O k start 5 f 200 $M $P > $W/p$1.txt; }
for g in $(seq 0 19); do for j in 0 1; do pow $((g * 2 + j)) & done; wait; done; L=0; for i in $(seq 0 39); do [ "$(game p$i.txt)" = 1 ] && [ "$(val p$i.txt opt | cut -c1-7,10-)" = "$(val 2.txt opt | cut -c1-7,10-)" ] || L=$((L + 1)); done
X=$(python3 -I - $W <<'Y'
import sys, struct; n = 0
for i in range(40):
    d = open(f'{sys.argv[1]}/p{i}.cut', 'rb').read(); A = d.index(b'MAGPIE\0', 5 * 8192)
    for k in (1, 2):
        b = A + k * 8192; size, c, s = struct.unpack('>HHI', d[b + 8:b + 16]); t = 0x4D47 + c
        for x in d[b + 16:b + 16 + (size if size < 8177 else 0)]: t = (t * 31 + x) & 0xffffffff
        n += t != s
print(n)
Y
); V=$(for i in $(seq 0 39); do val p$i.txt opt | cut -c1-14; done | sort | uniq -c | awk '{printf "%s ", $1}')
say "the power goes while the card is written, 40 moments, $X of them with a copy half written (light and dark afterwards: $V): lost" $L 0; [ "$X" -gt 0 ] || { bad=$((bad + 1)); echo "BAD  no moment hit the writing"; }
# the power goes while the game's file is made on a card with somebody else's game: that one must stay, and the next start must be able to make its own
new() { card n$1 others; run n$1 f 300 k down 4 k down 4 d a f $(($1 * 4 + 2)) > /dev/null; run n$1 $play > $W/n$1.txt; }
for g in 0 1 2 3 4 5 6 7 8 9; do for j in 0 1; do new $((g * 2 + j)) & done; wait; done; L=0; for i in $(seq 0 19); do [ "$(val n$i.txt store_state)" = "store_state: 00" ] && python3 -I - $W/n$i.USA.raw <<'Y' || L=$((L + 1)); done
import sys; d = open(sys.argv[1], 'rb').read(); D = d[8192:3 * 8192]; sys.exit(not (d[5 * 8192:12 * 8192] == b'\x77' * (7 * 8192) and b'GXXE01' in D and b'MAGP00' in D))
Y
say "the power goes while the file is made, 20 moments: the card or the other game harmed" $L 0
say "nothing read or written where nothing is" "$(cat $W/*.txt | grep -c Invalid)" 0; rm -f $W/*.cut $W/*.before; echo "$ok ok, $bad bad"; [ $bad = 0 ]
