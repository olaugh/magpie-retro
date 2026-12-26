#!/bin/zsh
# tools/cuttest.sh SEEDS...: a game by the robot up to some turn; the person passes, and the save of that is cut short after some bytes, power off, on again, LAST GAME: the game must be as it was before the pass, byte for byte (the other of the two records)
# CUT=n: after n bytes. DIFFERENT with two turns more is right when the cut fell into the filling after the record (seed 66: 147 bytes at most, cut at 162): then the new one is whole
cd "$(dirname $0)/.."; W=snap/common/build; d=CSW24; G=build/g2_$d; mkdir -p build/cut
for s in $@; do x=build/cut/$s; STOP=$((s*7%22+1)) perl -e 'alarm 100; exec @ARGV' tools/ng$d $G/magpie.neo -sym $G/p.sym f 90 R $G/rsym $W/$d.gen.lex $W/$d.gen.lvs 1 $s f 700 m G 2816 $x.a cut ${CUT:-$((s*37%190))} k S 4 f 10 k D 4 k A 4 f 10 k D 4 k A 4 f 500 b svfail cards k A 3 f 60 b side s $x.png m G 2816 $x.b > $x.txt 2>&1
 python3 -I - $x.a $x.b $s "$(grep -c 'power cut' $x.txt)" <<'Q'
import sys
a, b = (open(f, 'rb').read() for f in sys.argv[1:3]); d = [i for i in range(len(a)) if a[i] != b[i] and not a[100] <= i < 100 and not (168 <= i < 2328 and (i - 168) % 36 >= 32) and not 2328 <= i < 2334 and i < 2336]
print('seed %s: %d turns, cut %s times: %s' % (sys.argv[3], a[163], sys.argv[4], 'the game before' if not d else 'DIFFERENT at %s (%d turns)' % (d[:8], b[163])))
Q
done
