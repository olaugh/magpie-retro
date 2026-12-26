# sheet.py OUT.png PER_ROW TIMES A.raw B.raw ...: several pictures on one sheet
import sys,os; sys.argv0=sys.argv; a=sys.argv; sys.argv=[a[0],a[4],'/dev/null','1']
src=open(os.path.dirname(os.path.abspath(__file__))+'/pic.py').read(); exec(src[:src.index('d=open(')])
n,k=int(a[2]),int(a[3]); P=[open(f,'rb').read() for f in a[4:]]; rows=[]
for i in range(0,len(P),n):
    q=P[i:i+n]+[bytes(61440)]*(n-len(P[i:i+n]))
    for y in range(240): r=b'\0'+b'\x80\0\x80\x80\0\x80'.join(b''.join(PAL[p&63].to_bytes(3,'big')*k for p in d[y*256:y*256+256]) for d in q); rows+=[r]*k
    rows+=[b'\0'+b'\x80\0\x80'*((256*k)*n+2*(n-1))]*2
png(a[1],256*k*n+2*(n-1),len(rows),b''.join(rows))
