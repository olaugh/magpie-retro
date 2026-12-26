#!/bin/zsh
# builds play/bench and prints frames per turn: X="extra C flags" EXTRA="objects"
source /private/tmp/claude-501/mkb.sh > /dev/null
S=$(m68k-elf-nm build/bench.elf); a(){ echo $S | awk -v n=$1 '$3==n{print substr($1,3)}'; }
../../common/tools/gx build/bench.bin u $(a done) 4 60000 l $(a lost) d $(a took) 240 | python3 -c "
import sys
l=sys.stdin.read().split('\n'); t=[int(x) for x in l[2].split()]; g=[x for i in range(4) for x in t[60*i:60*i+60] if x]
s=sorted(g); print(l[0],'sum',l[1],'| turns',len(g),'| seconds: mean %.2f median %.2f 90%% %.2f worst %.2f'%(sum(g)/len(g)/60,s[len(s)//2]/60,s[int(len(s)*.9)]/60,s[-1]/60))"
