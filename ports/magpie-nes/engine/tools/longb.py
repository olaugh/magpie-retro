# longb.py: runs test/mk.sh and turns branches that do not reach into long ones, until all do
import subprocess,re,sys
for _ in range(20):
    r=subprocess.run(['test/mk.sh'],capture_output=True,text=True); e=re.findall(r'(src/\S+?)\((\d+)\): Error: Range error',r.stderr)
    if not e: print(r.stderr[-1500:]); break
    for f,l in set(e):
        L=open(f).read().split('\n'); i=int(l)-1; x=re.sub(r'\bb(eq|ne|cc|cs|mi|pl)\b',r'j\1',L[i],1); assert x!=L[i],L[i]; print(f,l,x.strip()); L[i]=x; open(f,'w').write('\n'.join(L))
