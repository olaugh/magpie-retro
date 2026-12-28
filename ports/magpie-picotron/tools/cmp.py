# compares positions with MAGPIE main: cmp.py <pos file> [n]
import sys,subprocess,re,os,tempfile
f=sys.argv[1]; pos=[l.rstrip('\n').split('|') for l in open(f)]
if len(sys.argv)>2: pos=pos[:int(sys.argv[2])]
# MAGPIE: a MAGPIE checkout (58905d4) with bin/magpie built and its data downloaded; LEX: NWL23 (default) or CSW24
S=os.environ['MAGPIE']; X=os.environ.get('LEX','NWL23')
cmd=f'set -lex {X} -leaves {X} -savesettings false -s1 equity -s2 equity -r1 best -r2 best -numplays 1 -threads 1 -poolshift 1.2\nset -pat {X} -pegadjust {X}_pegadjust\n'
for b,r,n,m,e,s1,s2 in pos: cmd+=f'cgp {b} {r} {s1}/{s2} 0;\ngenerate\n'
o=subprocess.run([S+'/bin/magpie'],input=cmd+'quit\n',capture_output=True,text=True,cwd=S).stdout
L=re.findall(r' 1:  (.*?)\s*$',o,re.M); bad=0
for p,l in zip(pos,L):
    w=l.split(); eq=w[-1]; mine=p[3].split(); e=int(p[4])/1000
    if p[3]=='ex': ok=l.lower().startswith(('(exch','exch','ex','-'))
    elif p[3]=='pass': ok='pass' in l.lower()
    else:
        t=re.sub(r'[^A-Za-z.]','',re.sub(r'\([^)]*\)',lambda z:'.'*len(re.sub(r'[()]','',z[0])),w[1]))
        ok=w[0]==mine[0] and t==mine[1] and mine[2] in w[-3:]
    play=ok
    if ok and p[3]!='pass': ok=abs(float(eq)-e)<=.0101
    if not ok:
        bad+=1
        if bad<=5: print('DIFF' if not play else 'EQUITY','|'.join(p),'<>',l)
print(f,'positions',len(pos),'answers',len(L),'mismatches',bad)
