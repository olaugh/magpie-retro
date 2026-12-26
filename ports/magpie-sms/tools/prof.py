# prof.py DIR NAME < output of run's p: where the samples (one a frame) fall, by label
import sys,re,collections,bisect
D=sys.argv[1]; m=open(D+'/'+sys.argv[2]+'.map').read(); base={}
# module bases in the order linked: from global symbols
gl={}
for a,s,mod in re.findall(r'^\s+([0-9A-F]{8})\s+(\S+)\s+(\S+)\s*$',m,re.M): gl.setdefault(mod,{})[s]=int(a,16)
L=[]
for mod in gl:
    try: t=open('%s/%s.sym'%(D,mod)).read()
    except OSError: continue
    sy=[(s,int(a,16)) for s,a in re.findall(r'^\s+(?:[0-9A-F]\s+)?(\S+)\s+([0-9A-F]{8})\s+[RLG]+',t,re.M)]
    lst=open('%s/%s.lst'%(D,mod)).read(); lab=[]; code=1; area={}
    for q in lst.split('\n'):
        z=re.match(r'^.*\.area\s+(\S+)',q)
        if z: code='CODE' in z.group(1)
        z=re.match(r'^\s+([0-9A-F]{8}).*?\s\d+ (\w+)::?(?:\s|$)',q)
        if z and code: lab.append(z.groups())
    # split by code area: labels whose global address is known give the base
    off=collections.Counter(gl[mod][s]-int(a,16) for a,s in lab if s in gl[mod] and gl[mod][s]&0xFFFF<0x8000)
    if off:
        b=off.most_common(1)[0][0]
        for a,s in lab:
            x=int(a,16)+b
            if s in gl[mod] and gl[mod][s]!=x: continue
            if (x&0xFFFF)<0x8000 and '$' not in s: L.append((x&0xFFFF,s))
L=sorted(set(L)); K=[a for a,_ in L]; c=collections.Counter(); n=0
for w in sys.stdin.read().split():
    p=int(w,16)&0xFFFF; i=bisect.bisect_right(K,p)-1; c[L[i][1] if i>=0 else '?']+=1; n+=1
for s,k in c.most_common(28): print('%5.1f%% %s'%(100*k/n,s))
