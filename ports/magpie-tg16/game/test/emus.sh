#!/bin/zsh
# game/test/emus.sh DICT [FRAMES] [SEED]: MAGPIE against itself, a whole game and its review with every simulation, in our emulator, Mesen's core and Geargrafx's (tools/emus.sh). With the same presses and
# a card whose games have a fixed seed the three must end with the same video RAM: picture, turns, grades, sums
cd "$(dirname "$0")/../.."; D=${1:-CSW24}; N=${2:-170000}; S=${3:-12345}; T=${O:-/private/tmp/claude-501/tg16}; R=build/magpie-seed-$D.pce; python3 -I game/build.py $D -seed $S > /dev/null || exit 1
E=(100:64 104:0 130:1 134:0 160:16 164:0 300:1 304:0 360:32 364:0); for ((i=3300; i<N-2000; i+=3000)); do E+=($i:16 $((i+4)):0); done
(build/hx $R $N $E -v $T/e.$D.hx -o $T/e.$D.hx.ppm) & (nice $T/px $R $N $E -v $T/e.$D.px -o $T/e.$D.px.ppm) & (nice $T/gx $R $N $E -v $T/e.$D.gx -o $T/e.$D.gx.ppm > /dev/null) & wait
python3 -I - $T/e.$D <<'P'
import sys
# only what the game has written: Mesen's video RAM is noise at first
a=[open(sys.argv[1]+x,'rb').read() for x in ('.hx','.px','.gx')]; bad=0; w=lambda z,i: z[2*i:2*i+2]
arms=[a[0][2*(0x4F00+87*s+1)] for s in range(35)]; turns=sum(1 for n in arms if n)
seen=[y*64+x for y in range(28) for x in range(40)]+list(range(0x800,0x4E00)); log=[(k//24)*64+40+k%24 if k<672 else 0x700+k-672 for k in range(13*turns)]; sims=[0x4F00+87*s+k for s in range(35) for k in (range(3+14*arms[s]) if arms[s] else (0,1)) if arms[s]]
for n,l in (('the picture',seen),('the %d turns and grades'%turns,log),('the %d simulations'%turns,sims)):
    for k,e in ((1,'Mesen'),(2,'Geargrafx')): d=sum(w(a[0],i)!=w(a[k],i) for i in l); bad+=d; print(n+', '+e+':',d,'of',len(l),'words differ')
sys.exit(bad!=0 or not turns)
P
