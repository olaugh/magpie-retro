#!/bin/zsh
# game/test/saves.sh [DICT] [FRAMES] [SEED]: MAGPIE against itself with a backup RAM, in our emulator, Mesen's core and Geargrafx's; the power goes after FRAMES pictures; then the card is begun anew with what the backup RAM holds,
# and LAST GAME is chosen. The files must be the same in all three, and so must the turns before and after
cd "$(dirname "$0")/../.."; D=${1:-CSW24}; N=${2:-1700}; S=${3:-12345}; T=${O:-/private/tmp/claude-501/tg16}; R=build/magpie-seed-$D.pce; python3 -I game/build.py $D -seed $S > /dev/null || exit 1
A=(100:64 104:0 130:1 134:0 160:16 164:0 300:1 304:0 360:32 364:0); B=(100:16 104:0 160:1 164:0 700:8 704:0)
one() { nice $1 $R $N $A -cd -v $T/s.$2.v -b $T/s.$2.b -o $T/s.$2.1.ppm > /dev/null && nice $1 $R 900 $B -cd -B $T/s.$2.b -v $T/s.$2.w -b $T/s.$2.c -o $T/s.$2.2.ppm > /dev/null; }
(one build/hx hx) & (one $T/px px) & (one $T/gx gx) & wait
python3 -I - $T/s <<'P'
import sys
rd=lambda e,x: open(sys.argv[1]+'.'+e+'.'+x,'rb').read(); bad=0; at=[(k//24)*64+40+k%24 if k<672 else 0x700+k-672 for k in range(780)]
def ours(b):
    a=16
    while 1:
        n=b[a]|b[a+1]<<8
        if not n: return b''
        s=sum(b[a+2:a+n:2])+256*sum(b[a+3:a+4])+sum(b[a+5:a+n:2])
        if b[a+6:a+12]==b'MAGPIE': return (sum(b[a+4:a+n])+b[a+2]+256*b[a+3])%65536==0 and b[a:a+n] or b'sum'
        a+=n
def turns(v,n): return [v[2*i:2*i+2] for i in at[:13*n]]
f=ours(rd('hx','b')); g=2*26; n=0
while n<48 and f[16+g+7+15*n+14]: n+=1
print(n,'turns kept, a file of',len(f),'bytes'); bad+=len(f)!=795 or n<4
for e in ('hx','px','gx'):
    q=ours(rd(e,'b')); r=ours(rd(e,'c')); t=turns(rd(e,'v'),n)==turns(rd('hx','v'),n); u=turns(rd(e,'w'),n)==turns(rd(e,'v'),n); bad+=(q!=f)+(not t)+(not u)+(r[4:16+g]!=q[4:16+g] or r[16+g+7:16+g+7+15*n]!=q[16+g+7:16+g+7+15*n])
    print(e,'file as ours:',q==f,', turns as ours:',t,', turns after LAST GAME as before:',u,', turns kept still there:',r[16+g+7:16+g+7+15*n]==q[16+g+7:16+g+7+15*n])
sys.exit(bad!=0)
P
