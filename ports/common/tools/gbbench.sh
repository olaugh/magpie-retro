#!/bin/zsh
# runs play/build/bench.gb: gbbench.sh dmg|cgb GAMES
cd "$(dirname "$0")/../../magpie-gameboy/play"; export BOOT=../../tools-dl/sameboy/build/bin/BootROMs; a(){ grep -E "^DEF _$1 " build/bench.tmp.noi | sed 's/.*0x//'; }
../../common/tools/gbx build/bench.gb $1 u $(a done) $2 ${3:-20000} d $(a lost) 2 d $(a took) 100 d $(a track) 100 | python3 -c "
import sys
l=sys.stdin.read().split('\n'); l=[x for x in l if not x.startswith('Wrote')]; q=[int(x) for x in l[1].split()]; t=[int(x) for x in l[2].split() if x!='0']; r=[int(x) for x in l[3].split()][:len(t)]; s=sorted(t)
print('$1',l[0],'sum %08x'%(q[0]|q[1]<<16),'| turns',len(t),'| search seconds: mean %.2f median %.2f 90%% %.2f worst %.2f'%(sum(t)/len(t)/60,s[len(s)//2]/60,s[int(len(s)*.9)]/60,s[-1]/60),'| rack %.2f'%(sum(r)/len(r)/60)); print(t[:12])"
