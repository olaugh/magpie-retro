#!/bin/zsh
# test/same.sh: the show ROM with the same presses in the three emulators, short ones and long: is every word of the picture the same when the simulation is through? And the plays, sums and all
cd "$(dirname "$0")/.."; T=${O:-/private/tmp/claude-501/tg16}
try() { n=$1; shift; a=$1; shift; for e in build/hx $T/px $T/gx; do $e build/show.pce $a $@ -v $T/v.${e:t} -r $T/r.${e:t} > /dev/null; done
 python3 -c "
import sys       # beside the 40 columns and under the 28 rows of the map stands whatever was there
s=[l.split() for l in open('build/show.sym')]; at=[int(l[0],16) for l in s if l[-1]=='sim'][0]-0x2000
V=[open('$T/v.'+e,'rb').read()[:2*0x4E00] for e in('hx','px','gx')]; R=[open('$T/r.'+e,'rb').read()[at:at+128] for e in('hx','px','gx')]
print('$n: words of the picture (19040 that can be seen) that differ from ours:',*[sum(V[0][i:i+2]!=v[i:i+2] for i in range(0,len(v),2) if i>=0x1000 or ((i>>1&63)<40 and i<0xE00)) for v in V[1:]],' the sums',*['the same' if r==R[0] else 'DIFFERENT' for r in R[1:]],' samples',R[0][126]|R[0][127]<<8)"; }
try "board" 6000
try "review, light, short presses" 7000 200:8 202:0 400:2 402:0
try "review, position 3, MORE" 14000 200:8 206:0 500:4 506:0 800:4 806:0 9000:1 9003:0
