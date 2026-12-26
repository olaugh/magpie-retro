#!/bin/bash
# The memory card. A game is begun and settings are changed with the buttons, the power goes off (the emulator ends; only the card's file stays), and the next start must have both. Then the newer copy is damaged, then both;
# no card; a full one; one that was never formatted; one with a damaged directory; one with somebody else's game; and the power goes off at many moments while the card is written. tools/savetest.sh
cd "$(dirname "$0")/.."; W=work/savetest; rm -rf $W; mkdir -p $W; I=build/MAGPIE.cue; C=MAGPIE.0.mcr; ok=0; bad=0
run() { D=$1; shift; mkdir -p $W/$D; tools/run.sh $I -q -sav $W/$D -sym build/magpie.sym "$@"; }
say() { if [ "$2" = "$3" ]; then ok=$((ok + 1)); echo "ok   $1"; else bad=$((bad + 1)); echo "BAD  $1: $(echo "$2" | cut -c1-90) / $(echo "$3" | cut -c1-90)"; fi; }
val() { grep "^$2:" $W/$1; }
card() { mkdir -p $W/$1; python3 tools/mkcard.py $W/$1/$C "$2" $3; }
D3="k down 4 k down 4 k down 4"
card a empty; run a f 640 k start 5 f 150 k start 5 f 20 $D3 $D3 k x 4 f 20 k x 4 f 30 $D3 k x 4 f 20 k o 4 f 10 k o 4 f 60 r opt 5 r G 60 r store_state 1 > $W/1.txt
say "settings were changed (light, vowels first)" "$(val 1.txt opt | cut -c1-14)" "$(val 1.txt opt | grep -v ' 00000000 02000000 000001ff 0002' | cut -c1-14)"
run a f 640 r opt 5 > $W/2.txt; say "settings after power off" "$(val 1.txt opt)" "$(val 2.txt opt)"
run a f 640 k start 5 f 100 r G 60 > $W/3.txt; say "the game after power off" "$(val 1.txt G | cut -c1-500)" "$(val 3.txt G | cut -c1-500)"
[ "$(val 1.txt G | tr -d ' 0')" != "G:" ] || { bad=$((bad + 1)); echo "BAD  there was no game"; }
harm() { python3 -I - "$1" "$2" <<'P'
import sys, struct
f, which = sys.argv[1:]; d = bytearray(open(f, 'rb').read()); A = d.index(b'BAMAGPIE') // 128 * 8192 + 256
where = lambda at: A + at
for at, room in ((0, 128), (0x200, 3072), (0x1A00, 7168)):
    n = [struct.unpack('<H', d[where(at + i * room) + 10:where(at + i * room) + 12])[0] if d[where(at + i * room):where(at + i * room) + 3] == b'MAG' else -1 for i in (0, 1)]
    for i in (0, 1):
        if n[i] >= 0 and (which == 'both' or n[i] == max(n)): d[where(at + i * room) + 30] ^= 0x41
open(f, 'wb').write(d)
P
}
cp -r $W/a $W/b; harm $W/b/$C newer; run b f 640 r opt 5 k start 5 f 100 r G 60 r store_state 1 > $W/5.txt; n=$(val 5.txt G | tr -d ' 0'); [ "$n" != "G:" ] && [ -n "$n" ] && a=1 || a=0; say "the older copy does when the newer is damaged" $a 1
cp -r $W/a $W/c; harm $W/c/$C both; run c f 640 r opt 5 r G 60 > $W/6.txt; say "both damaged: starts as new" "$(val 6.txt G | tr -d ' 0')" "G:"
play="f 640 k start 5 f 200 r G 8 r store_state 1"; game() { n=$(val $1 G | tr -d ' 0'); [ "$n" != "G:" ] && [ -n "$n" ] && echo 1 || echo 0; }
(export NOCARD=1; run none $play s $W/none.ppm > $W/none.txt); say "no card: a game can be played" "$(game none.txt)" 1; say "no card: it says so" "$(val none.txt store_state)" "store_state: 00000001"
for k in full:4 blank:5 damaged:2; do n=${k%:*}; card $n $n; cp $W/$n/$C $W/$n.before; run $n $play s $W/$n.ppm > $W/$n.txt; say "$n card: a game can be played" "$(game $n.txt)" 1; say "$n card: known as such" "$(val $n.txt store_state)" "store_state: 0000000${k#*:}"; cmp -s $W/$n/$C $W/$n.before && x=1 || x=0; say "$n card: not a byte was changed" $x 1; done
card others others work/turn.sav; run others $play > $W/others.txt; say "beside another game's file: saved" "$(val others.txt store_state)" "store_state: 00000000"; python3 -I - $W/others/$C <<'P' && x=1 || x=0
import sys; d = open(sys.argv[1], 'rb').read(); sys.exit(not (d[8192:16384] == b'\x77' * 8192 and d[128 + 10:128 + 22] == b'BASLUS-00001'))
P
say "beside another game's file: that is untouched" $x 1
# the power goes at 24 moments while the menu's change is written: the next start must have the old settings or the new, never none; the game is there
cp -r $W/a $W/p; T=0; N=0; O="$(val 2.txt opt)"; pow() { cp -r $W/a $W/p$1; run p$1 f 640 k start 5 f 100 k start 5 f 20 $D3 $D3 k x 4 f 20 k x 4 f $1 > /dev/null; run p$1 f 640 r opt 5 k start 5 f 100 r G 60 > $W/p$1.txt; }
for g in 0 1 2 3 4 5; do for j in 0 1 2 3; do pow $((g * 4 + j)) & done; wait; done
for i in $(seq 0 23); do o="$(val p$i.txt opt)"; case "$o" in "$O") N=$((N + 1));; "opt: ${O:5:6}0"*|*) [ "${o:13}" = "${O:13}" ] && T=$((T + 1));; esac; [ "$(val p$i.txt G | cut -c1-500)" = "$(val 3.txt G | cut -c1-500)" ] || { bad=$((bad + 1)); echo "BAD  the game after the power went at $i"; }; done
say "the power goes while the card is written, 24 moments: $N old, $T new" $((N + T)) 24
# the same while the game is written, 1.7 KB and more, after a pass and after MAGPIE's answer: 40 screens one after the other. The next start must have the game as it was, or with the turn, or with both
gn() { grep '^G:' $1 | cut -c1-900 | md5; }; cut_() { mkdir -p $W/q$1; cp samplepos/turn.mcr $W/q$1/$C; run q$1 f 700 k start 5 f 420 k start 5 f 20 k down 4 k x 4 f 10 k down 4 hold x f $1 > /dev/null; cp $W/q$1/$C $W/q$1.cut; run q$1 f 700 k start 5 f 340 r G 200 r know 6 > $W/q$1.txt; }
for g in 0 1 2 3 4 5 6 7 8 9; do for j in 0 1 2 3; do cut_ $((g * 4 + j)) & done; wait; done
M=0; for i in $(seq 0 39); do [ "$(game q$i.txt)" = 1 ] || M=$((M + 1)); done; V=$(for i in $(seq 0 39); do gn $W/q$i.txt; done | sort | uniq -c | awk '{printf "%s ", $1}')
X=$(python3 -I - $W <<'P'
import sys, struct; n = 0
for i in range(40):
    d = open(f'{sys.argv[1]}/q{i}.cut', 'rb').read()
    for k in (0, 1):
        b = 8192 + 256 + 0x200 + k * 3072; size, c, s = struct.unpack('<HHI', d[b + 8:b + 16]); t = 0x4D47 + c
        for x in d[b + 16:b + 16 + size]: t = (t * 31 + x) & 0xffffffff
        n += t != s
print(n)
P
); say "the power goes while the game is written, 40 moments, $X of them with a copy half written (games found, by kind: $V): lost" $M 0; [ "$X" -gt 0 ] || { bad=$((bad + 1)); echo "BAD  no moment hit the writing"; }
say "no crash" "$(cat $W/*.txt | grep -c 'EXCEPTION\|CRASH')" 0; echo "$ok ok, $bad bad"; [ $bad = 0 ]
