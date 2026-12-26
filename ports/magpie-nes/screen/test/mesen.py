# mesen.py: the same buttons on Mesen's core (../tools/nx.cpp) and on n5.c; settled pictures compared, all 61440 points
import subprocess,os,shutil
D=os.path.dirname(os.path.abspath(__file__))+'/../build/'; NX='/private/tmp/claude-501/nes/mesen/nx'; H='/private/tmp/claude-501/nes/screen-home'
K=dict(zip('absTudlr',eval(os.environ.get('BITS','[128,64,32,16,1,2,4,8]')))); bad=0
S={'title':'','position 1':'T 900','a tile laid':'T 900 u2 r3 a l a 60','menu':'T 900 T 60','unseen':'T 900 r8 a 80','options, light':'d5 a 60 d a 200','position 2, light':'s d5 a 60 d a 200 b 60 u5 T 900','exchange':'s2 T 900 T 60 a 60 a r2 a 60','summary':'s3 30 T 300 a 420','a turn':'s3 30 T 300 b 800 a 500','no labels, no points':'T 900 T 40 d5 a 60 a 200 d2 a 260'}
def run(i): 
    n,s=i; t=150; ev=[]; w=s.split()
    for x in w:
        if x[0].isdigit(): t+=int(x); continue
        for _ in range(int(x[1:] or 1)): ev+=['%d:%d'%(t,K[x[0]]),'%d:0'%(t+3)]; t+=8
    t+=60; o=H+'/'+n.replace(' ','_').replace(',',''); shutil.rmtree(o,1); os.makedirs(o)
    p=subprocess.run(['perl','-e','alarm 100; exec @ARGV',NX,D+'demo.nes',str(t),*ev,o+'/m.ppm'],env={**os.environ,'NXHOME':o},capture_output=True,text=True)
    r=n.replace(' ','_').replace(',','')+'.raw'; subprocess.run([D+'shot',D+'demo.nes',D+'demo.sym',o,'150',*w,'60',r],capture_output=True)
    a=open(o+'/m.ppm','rb').read()[-61440*3:]; b=open(o+'/'+r,'rb').read(); src=open(D+'../test/pic.py').read(); pal=[int(x,16) for x in src.split("PAL=[int(x,16) for x in '")[1].split("'")[0].split()]
    d=sum(a[j*3:j*3+3]!=pal[b[j]&63].to_bytes(3,'big') for j in range(61440)); return n,d
from concurrent.futures import ThreadPoolExecutor
for n,d in ThreadPoolExecutor(2).map(run,S.items()): print('%-24s %d points differ'%(n,d)); bad+=d
raise SystemExit(bad!=0)
