#!/bin/zsh
# tools/savetest.sh SEEDS...: a game by the robot up to some turn, power off, on again, LAST GAME: is common/'s G the same, byte for byte
cd "$(dirname $0)/.."; W=snap/common/build; d=CSW24; G=build/g2_$d
for s in $@; do x=build/sv$s; STOP=$((s*7%22+1)) perl -e 'alarm 100; exec @ARGV' tools/ng$d $G/magpie.neo -sym $G/p.sym f 90 R $G/rsym $W/$d.gen.lex $W/$d.gen.lvs 1 $s f 30 m G 2816 $x.a b svanswer cards off f 150 k A 3 f 40 m G 2816 $x.b > $x.txt 2>&1
 python3 -I - $x.a $x.b $s "$(tail -2 $x.txt | tr '\n' ' ')" <<'P'
import sys
a, b = (open(f, 'rb').read() for f in sys.argv[1:3]); d = [i for i in range(len(a)) if a[i] != b[i] and not a[100] <= i < 100 and not (168 <= i < 2328 and (i - 168) % 36 >= 32) and not 2328 <= i < 2334 and i < 2336]    # the bag beyond its count is nothing; ranks and grades are worked out again; the clock has gone on
print('seed %s: %d turns, answer and calls %s: %s' % (sys.argv[3], a[163] if a[163] < 61 else -1, sys.argv[4], 'the same' if not d else 'DIFFERENT at %s' % d[:12]))
P
done
