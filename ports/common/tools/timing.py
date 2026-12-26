import sys
L=[l for l in sys.stdin.read().split('\n') if l.strip() and not l.startswith('Wrote')]; n=int(L[1].split()[0]); d=[int(x) for x in L[3].split()][:n]
T={}; up=[]
for x in d:
    k=x>>12
    if k==0: up.append(x)
    else: T.setdefault(k,[]).append((x&4095)/60)
f=lambda t:'%6.2f mean %6.2f worst'%(sum(t)/len(t),max(t)) if t else '-'
print('%-8s %s sum %s'%(sys.argv[1],L[0],L[2])); print('    setting up %.3f s | no blank (%d turns) %s'%(sum(up)/len(up)/60,len(T.get(1,[])),f(T.get(1))))
print('    a blank (%d turns): all %s | 8 letters %s | 4 letters %s | 1 letter %s'%(len(T.get(5,[])),f(T.get(5)),f(T.get(2)),f(T.get(3)),f(T.get(4))))
