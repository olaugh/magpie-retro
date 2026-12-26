# prof.py PROFILE PROGRAM.map OBJDIR [LABELS]: where the clocks of an x88 run went, by routine (and by every label of the assembly, with LABELS)
import sys,re,subprocess,os,bisect
prof=[tuple(int(x,16) if i==0 else int(x) for i,x in enumerate(l.split())) for l in open(sys.argv[1])]
segs=[]
sym=[]
for l in open(sys.argv[2]):
    m=re.match(r'(\S+)_TEXT\s+CODE\s+AUTO\s+(\w+):(\w+)\s+(\w+)',l) or re.match(r'()_TEXT\s+CODE\s+AUTO\s+(\w+):(\w+)\s+(\w+)',l)
    if m: segs.append((int(m[2],16)*16+int(m[3],16),m[1],int(m[4],16)))
    m=re.match(r'(\w{4}):(\w{4})[+*]?\s+(\S+)$',l)
    if m: a=int(m[1],16)*16+int(m[2],16); sym.append((a,m[3]))
lim=max(b+n for b,_,n in segs); sym=[s for s in sym if s[0]<lim]
d=sys.argv[3]
pub={n:a for a,n in sym}
for f in os.listdir(d):
    if not f.endswith('.o'): continue
    out=subprocess.run(['wdis',d+'/'+f],capture_output=True,text=True).stdout; seg=None; here={}
    for l in out.splitlines():
        m=re.match(r'Segment:\s+(\S+)',l)
        if m: seg=m[1].split('_TEXT')[0] if '_TEXT' in m[1] else None; continue
        m=re.match(r'([0-9A-F]{4})\s+(\w+):?\s*$',l) or re.match(r'([0-9A-F]{4})\s+(\w+):',l)
        if m and seg is not None and not re.match(r'L\$',m[2]): here.setdefault(seg,[]).append((int(m[1],16),m[2]))
    for seg,v in here.items():      # where this file's part of the segment is: by a name the map has too
        off=[pub[n]-o for o,n in v if n in pub] or [b for b,n,z in segs if n==seg]
        if off: sym+=[(off[0]+o,n) for o,n in v]
sym=sorted(set(sym)); at=[s[0] for s in sym]; tot={}; n={}
for a,c,k in prof:
    i=bisect.bisect_right(at,a)-1; s=sym[i][1] if i>=0 else '?'
    tot[s]=tot.get(s,0)+c; n[s]=max(n.get(s,0),k)
t=sum(tot.values()); print('%.1f s'%(t/4772727))
for s,c in sorted(tot.items(),key=lambda x:-x[1])[:int(os.environ.get('TOP',40))]: print('%6.2f%% %8.2f s %9d  %s'%(100*c/t,c/4772727,n[s],s))
