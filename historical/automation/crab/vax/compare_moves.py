#!/usr/bin/env python3
"""Run movetest on the VAX, carry its output, dict.o and the crab binaries out by tape,
and compare with the host reference build. usage: compare_moves.py [GAMES] [SEED]"""
import sys,os,subprocess,shutil,hashlib
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from vaxcon import *; import mktap
G=sys.argv[1] if len(sys.argv)>1 else '100'; S=sys.argv[2] if len(sys.argv)>2 else '1'
N=('web2','words','thomas-before','thomas-after')
D=os.environ.get('CRAB_VAX_DIR',ROOT+'/disk-images/crab/vax43'); T=D+'/out.tap'
if os.path.exists(T): os.remove(T)
v=Vax(D,'out.tap',log=D+'/compare.log'); v.login()
for l in N:
    print(v.cmd(f'cd /usr/crab/{l}; time movetest {G} {S} ui > moves.txt; wc moves.txt; sum moves.txt',3600))
print(v.cmd('cd /usr/crab; rm -f /tmp/l; for i in '+' '.join(N)+'; do strip $i/movetest; echo $i/moves.txt $i/crab $i/movetest $i/dictionary/dict.o >>/tmp/l; done'))
print(v.cmd('tar cf /dev/rmt12 `cat /tmp/l` words/*.o words/dictionary/compdict words/dictionary/dawgstats web2/dictionary/dawgstats',300))
v.halt()
O=ROOT+'/emulators/build/crab/vax-out'; shutil.rmtree(O,ignore_errors=True); os.makedirs(O)
mktap.extract(T,O+'/f'); subprocess.check_call(['tar','xf',O+'/f0','-C',O]); os.remove(O+'/f0')
ok=True
for l in N:
    H=f'{ROOT}/emulators/build/crab/host/{l}'
    host=subprocess.run([H+'/movetest',G,S,'ui'],capture_output=True).stdout
    vax=open(f'{O}/{l}/moves.txt','rb').read()
    n=sum(1 for x in vax.split(b'\n') if x.startswith(b'g') and b' t' in x)
    print(l,'positions',n,'moves identical:',host==vax,'dict.o identical:',open(H+'/dict.o','rb').read()==open(f'{O}/{l}/dictionary/dict.o','rb').read())
    ok&=host==vax
sys.exit(not ok)
