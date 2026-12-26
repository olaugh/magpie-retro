# sheet.py OUT.png COLUMNS IN.ppm ..: pictures side by side, points doubled
import sys,subprocess,os
def rd(n):
    b=open(n,'rb').read().split(b'\n',3); w,h=map(int,b[1].split()); return w,h,b[3]
I=[rd(n) for n in sys.argv[3:]]; k=int(sys.argv[2]); W,H=I[0][:2]
while len(I)%k: I.append((W,H,bytes(W*H*3)))
o=b'P6\n%d %d\n255\n'%((W+4)*k,(H+4)*(len(I)//k))
for r in range(0,len(I),k):
    for y in range(H+4): o+=b''.join((i[2][y*W*3:(y+1)*W*3] if y<H else b'\xff\0\xff'*W)+b'\xff\0\xff'*4 for i in I[r:r+k])
t=sys.argv[1]+'.ppm'; open(t,'wb').write(o); subprocess.run([sys.executable,'-I',os.path.dirname(os.path.abspath(__file__))+'/../../tools/png.py',t,sys.argv[1],'2']); os.remove(t)
