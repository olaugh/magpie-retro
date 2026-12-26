#!/bin/bash
# host/same.c in the emulator and on the Mac: tools/bench.sh NAME LEXICON GAMES SEED WHAT [-4]. WHAT: 1 searches, 2 simulations, 4 endgames, 8 one tile in the bag. Says whether both found the same, then the console's times
set -u; cd "$(dirname "$0")/.."; make -s build/bench.elf build/same 2>&1 | grep -i error; n=$1; D=work/bench/$n; mkdir -p "$D"; echo "$2 $3 $4 $5" > "$D/CFG"
f=(CFG="$D/CFG"); for e in ${FILES:-NG LVS WK}; do f+=("$2.$e=words/$2.$e"); done
python3 tools/mkrom.py "$D/b.z64" ../tools-dl/n64-libdragon/libdragon/boot/bin/ipl3_prod.z64 build/bench.elf BENCH "${f[@]}" > /dev/null || exit 1
perl -e 'alarm shift; exec @ARGV' "${LIMIT:-560}" nice -n 10 build/n64 "$D/b.z64" ${6:-} -novk u "O END" 1000000 > "$D/log.txt" 2>&1; echo "emulator: $?"
DATA=words/ OUT=$D/host.txt build/same "$2" "$3" "$4" "$5"
python3 - "$D" <<'P'
import sys
d = sys.argv[1]; o = []; c = ''
for l in open(d + '/log.txt'):
    l = l.rstrip('\n')
    if l[:2] == 'O+': c += l[2:]
    elif l[:2] == 'O ': o.append(c + l[2:]); c = ''
h = open(d + '/host.txt').read().split('\n')[:-1]
if o == h: print('the same as on the Mac: %d lines, %d searches, %d simulations' % (len(h), sum('one ' in x for x in h), sum(x[:3] == 'sim' for x in h)))
else:
    print('DIFFERENT: %d lines, %d on the Mac' % (len(o), len(h)))
    for a, b in zip(o, h):
        if a != b: print(a[:300]); print(b[:300]); break
P
grep '^T\|EXC\|CRASH\|room' "$D/log.txt"; tail -1 "$D/log.txt"
