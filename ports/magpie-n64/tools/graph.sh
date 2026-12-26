#!/bin/bash
# words/*.NG from words/*.LEX: first a graph without a profile, then what the engine reads of it in some games on the Mac, then the graph again with that read most in front. HOT: bytes of it that a console with 4 MB keeps
set -e; cd "$(dirname "$0")/.."; make -s build/mkng build/same build/same_prof; mkdir -p work/graph; HOT=${HOT:-1700000}
one() { l=$1; D=work/graph/$l; mkdir -p $D; build/mkng words/$l.LEX $D/$l.NG 3000000 /dev/null $D/map > /dev/null; for e in LVS WK; do cp words/$l.$e $D/; done
  for s in 101 102; do PROF=$D/p$s DATA=$D/ OUT=/dev/null nice -n 10 build/same_prof $l ${GAMES:-12} $s 3 & done; wait
  python3 - $D <<'P'
import sys, bisect
d = sys.argv[1]; m = sorted(tuple(map(int, l.split())) for l in open(d + '/map')); at = [x[0] for x in m]; h = {}
for s in ('101', '102'):
    for l in open(d + '/p' + s):
        a, n = map(int, l.split()); i = m[bisect.bisect_right(at, a) - 1][1]; h[i] = h.get(i, 0) + n
open(d + '/hits', 'w').writelines('%d %d\n' % x for x in h.items())
P
  build/mkng words/$l.LEX words/$l.NG $HOT $D/hits; }
one NWL23 & one CSW24; wait
