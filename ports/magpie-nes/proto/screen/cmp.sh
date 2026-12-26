#!/bin/zsh
cd /private/tmp/claude-501/nes; scr/n5shot scr/demo_$1.nes 60 scr/n5.raw && python3 -I - $1 <<'P'
import re,sys
d=open('/private/tmp/claude-501/nes/scr/n5.raw','rb').read(); m=open('/private/tmp/claude-501/nes/scr/%s.ppm'%sys.argv[1],'rb').read()[15:]
P=[int(x,16) for x in re.search(r'P\[64\]=\{(.*?)\}',open('/private/tmp/claude-501/nes/mesen/nx.cpp').read()).group(1).replace('0x','').split(',')]
n=[i for i in range(61440) if P[d[i]&63].to_bytes(3,'big')!=m[3*i:3*i+3]]; print(sys.argv[1],'pixels that differ between n5 and Mesen:',len(n),[(i%256,i//256) for i in n[:8]])
P
