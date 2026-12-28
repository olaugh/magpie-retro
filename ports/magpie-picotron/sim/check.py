import re
for k in('time','fast'):
    for b in '012':
        P=lambda p:[(m[0],float(m[1]),float(m[2]),m[3]) for m in re.findall(r'(\S+) cross ([\d.]+) fr  search ([\d.]+) fr.*?(best .*)',open(p).read())]
        a,c=P(f'turns/{k}{b}.txt'),P(f'out/{k}{b}.txt')
        if len(a)!=len(c): print(k,b,'FAILED',open(f'out/{k}{b}.t').read()[:300]); continue
        ta,tc=sum(x[1]+x[2] for x in a),sum(x[1]+x[2] for x in c)
        w=max(abs(y[2]/x[2]-1) for x,y in zip(a,c))
        print(k,b,'real %.2f sim %.2f frames  diff %+.3f%%  worst turn %.2f%%  same plays %s  native s'%(ta,tc,100*(tc/ta-1),100*w,[x[3] for x in a]==[y[3] for y in c]),open(f'out/{k}{b}.t').read().split()[1])
