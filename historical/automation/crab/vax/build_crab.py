#!/usr/bin/env python3
"""Build Crab inside 4.3BSD on the emulated VAX-11/780 with its own cc, ld and compdict.
usage: build_crab.py [web2] [words] [thomas-before] [thomas-after]
Needs disk-images/crab/vax43/rq.dsk (install.exp). Result: /usr/crab/NAME/crab on that disk."""
import sys,os,subprocess,shutil
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from vaxcon import *; import mktap
#        source directory   word list  cc flags
T={'web2':('src-1.3','web2','-O'),'words':('src-1.3','words','-O'),
   'thomas-before':('thomas-1989','web2','-O -DBEFOREFIX'),'thomas-after':('thomas-1989','web2','-O')}
D=os.environ.get('CRAB_VAX_DIR',ROOT+'/disk-images/crab/vax43'); N=sys.argv[1:] or list(T)
S=D+'/stage'; shutil.rmtree(S,ignore_errors=True); os.makedirs(S)
for s in {T[n][0] for n in N}:
    subprocess.check_call(['cp','-R',f'{ROOT}/engines/crab/{s}/.',f'{S}/{s}']); shutil.copy(ROOT+'/tests/crab/movetest.c',f'{S}/{s}')
for l in {T[n][1] for n in N}: shutil.copy(f'{ROOT}/engines/crab/dictionaries/{l}-2to15.txt',f'{S}/{l}.txt')
subprocess.check_call(['tar','--format','v7','--uid','0','--gid','10','-cf',D+'/crab-src.tar','-C',S,'.'],env={**os.environ,'COPYFILE_DISABLE':'1'})
mktap.make(D+'/crab-src.tar',D+'/crab-src.tap')
v=Vax(D,'crab-src.tap',log=D+'/build.log'); v.login()
def do(c,t=300):
    print('VAX>',c); r=v.cmd(c,t); print(r); return r
do('test -d /usr/crab || mkdir /usr/crab; cd /usr/crab && rm -f */core && tar xpbf 20 /dev/rmt12; ls')
do('strings /vmunix | grep "BSD UNIX"')
for n in N:
    s,l,f=T[n]
    do(f'cd /usr/crab; rm -rf {n}; mkdir {n}; cd {s}; tar cf - . | (cd ../{n}; tar xpf -); cd ../{n}')
    do(f'cp ../{l}.txt dictionary/dict; cd dictionary')
    # 4.3BSD's default data limit (6 MB) is too small for compdict with web2
    do('csh -fc "limit datasize unlimited; time make CFLAGS=-O dict.o"; cat dawgstats; ls -l dict.o; file dict.o; nm dict.o',900)
    do(f'cd ..; time make "CFLAGS={f}" crab',900)
    do('file crab; size crab; ls -l crab')
    th='-DTHOMAS leave.o' if s!='src-1.3' else ''
    do(f'cc -O {th} -o movetest movetest.c genmove.o eval.o checks.o globals.o dictionary/dict.o; ls -l movetest',300)
v.halt()
