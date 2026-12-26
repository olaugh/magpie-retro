#!/usr/bin/env python3
"""Compare the recorded games played through Crab's screen on the VAX with the host build's prediction."""
import re,subprocess,os,sys
R=os.path.abspath(os.path.dirname(os.path.abspath(__file__))+'/../..')+'/'; bad=0
for b,s in (('web2',1989),('thomas-before',46579),('thomas-after',46579)):
    out=subprocess.run([R+f'emulators/build/crab/host/{b}/movetest','1',str(s),'ui'],capture_output=True,text=True).stdout
    host=[]
    for l in out.split('\n'):
        f=l.split()
        if len(f)>4 and f[1][0]=='t': host.append('pass' if f[4].startswith('pass') else f[4]+' '+f[5])
    ui=[]
    for l in open(R+f'game-records/crab/vax43-{b}-seed{s}.txt'):
        m=re.match(r' ?\d+\. You (\S+)\s+(\S+(?: \S+)?)\s+(\d+)\s+CRAB (\S+(?: [A-Za-z]+)?)\s+-?\d+--?\d+',l)
        if m: ui+=[m[2].strip()]+([m[4].strip()] if m[4]!='-' else [])
    print(b,s,'turns',len(ui),'recorded game = host prediction:',ui==host); bad|=ui!=host
sys.exit(bad)
