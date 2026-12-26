#!/bin/zsh
# same.sh LEXICON GAMES SEED WHAT [emulator's switches]: the same games on the Mac and on the console's emulator: every O line must be the same. Prints the times' table
cd ${0:a:h}/..; c="$1 $2 $3 $4"; n=work/run/same_$1_$3_$4; shift 4
python3 tools/mkdisc.py $n.iso build/loader.bin build/sametest.dol $(for l in NWL23 CSW24; do for e in GR LV WK; do echo $l.$e=words/$l.$e; done; done) "CFG=$c"
DATA=words/ OUT=$n.mac build/same ${=c} >/dev/null
nice perl -e 'alarm 1500; exec @ARGV' build/dolphin/Binaries/gcemu $n.iso -v null $@ w "O END" 2000000 > $n.raw 2> $n.err
python3 - $n <<'P'
import sys, collections
n = sys.argv[1]; o = []; t = collections.defaultdict(list)
for l in open(n + '.raw'):
    if l[:2] == 'O ': o.append(l[2:].rstrip('\n'))
    elif l[:2] == 'O+': o[-1] = o[-1]; o.append('+' + l[2:].rstrip('\n'))
    elif l[:2] == 'T ':
        w = l.split()
        if len(w) == 3: t[w[1]].append(int(w[2]))
r = []; acc = ''
for l in o:
    if l[:1] == '+': acc += l[1:]
    else: r.append(acc + l); acc = ''
m = [l.rstrip('\n') for l in open(n + '.mac')]
print('%s: %d lines on the Mac, %d on the console: %s' % (n, len(m), len(r), 'the same' if m == r else 'DIFFERENT, first %s' % next((str((a, b))[:600] for a, b in zip(m, r) if a != b), 'length')))
for k, v in sorted(t.items()): v.sort(); print('  %-8s n %4d  mean %9.0f us  median %8d  90%% %8d  max %8d' % (k, len(v), sum(v) / len(v), v[len(v) // 2], v[len(v) * 9 // 10], v[-1]))
P
grep CRASH $n.raw; tail -1 $n.err; rm $n.iso
