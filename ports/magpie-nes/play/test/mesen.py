# the game: the same buttons on Mesen's core (../tools/nx.cpp) and on n5.c; settled pictures compared, all 61440 points
import subprocess,os,shutil
D=os.path.dirname(os.path.abspath(__file__))+'/../build/'; NX='/private/tmp/claude-501/nes/mesen/nx'; H='/private/tmp/claude-501/nes/play-home'
K=dict(zip('absTudlr',eval(os.environ.get('BITS','[128,64,32,16,1,2,4,8]')))); bad=0
S={'title':'','options, light':'d4 a 60 d a 200','5 minutes':'u2 a 60','1 game':'a 200','1 menu':'a 200 T 60','1 unseen':'a 200 r9 a 100','0 game':'a 200','0 exchange':'a 200 T 30 a 60 u a 30 r a 40','0 light':'a 200 b 30 T 40 d5 a 60 d a 200 b 60 b 60','3 end':'a 300','3 summary':'a 300 a 400 d 60','3 review':'a 300 a 400 d 60 a 300','2 pass, reply':'a 200 T 40 d a 40 d a 700'}     # 0-3: from build/pos0.ram and so on
def run(i): 
    n,s=i; t=150; ev=[]; w=s.split()
    for x in w:
        if x[0].isdigit(): t+=int(x); continue
        for _ in range(int(x[1:] or 1)): ev+=['%d:%d'%(t,K[x[0]]),'%d:0'%(t+3)]; t+=8
    t+=60; o=H+'/'+n.replace(' ','_').replace(',',''); shutil.rmtree(o,1); os.makedirs(o)
    os.makedirs(o+'/Saves'); q=D+'pos%s.ram'%n[0]; q=q if os.path.exists(q) and n[1]==' ' else ''
    if q: shutil.copy(q,o+'/Saves/magpie_CSW24.sav')
    p=subprocess.run(['perl','-e','alarm 100; exec @ARGV',NX,D+'magpie_CSW24.nes',str(t),*ev,o+'/m.ppm'],env={**os.environ,'NXHOME':o},capture_output=True,text=True)
    r=n.replace(' ','_').replace(',','')+'.raw'; subprocess.run([D+'shot',D+'magpie_CSW24.nes',D+'magpie_CSW24.sym',o,'150',*w,'60',r],capture_output=True,env={**os.environ,**({'RAM':q} if q else {})})
    a=open(o+'/m.ppm','rb').read()[-61440*3:]; b=open(o+'/'+r,'rb').read(); src=open(D+'../../screen/test/pic.py').read(); pal=[int(x,16) for x in src.split("PAL=[int(x,16) for x in '")[1].split("'")[0].split()]
    d=sum(a[j*3:j*3+3]!=pal[b[j]&63].to_bytes(3,'big') for j in range(61440)); return n,d
from concurrent.futures import ThreadPoolExecutor
for n,d in ThreadPoolExecutor(2).map(run,S.items()): print('%-24s %d points differ'%(n,d)); bad+=d
raise SystemExit(bad!=0)
