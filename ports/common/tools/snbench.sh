#!/bin/zsh
# snbench.sh GAMES [FRAMES]: the benchmark on the Super NES
cd "$(dirname "$0")/../../magpie-snes/play"; a(){ awk -v n=$1 '$5==n{print $1;exit}' ${MAP:-build/bench.map}; }
../../common/tools/sx ${ROM:-build/bench.sfc} u $(a done) $1 ${2:-20000} d $(a lost) 2 d $(a took) 100 | python3 -c "
import sys
l=[x for x in sys.stdin.read().split('\n') if not x.startswith('Map')]; q=[int(x) for x in l[1].split()]; t=[int(x) for x in l[2].split() if x!='0']; s=sorted(t) or [0]
print(l[0],'sum %08x'%(q[0]|q[1]<<16),'| turns',len(t),'| seconds: mean %.2f median %.2f 90%% %.2f worst %.2f'%(sum(t)/max(1,len(t))/60,s[len(s)//2]/60,s[int(len(s)*.9)]/60,s[-1]/60)); print(t[:12])"
