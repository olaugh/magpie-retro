# the same buttons on Mesen's core with sprite memory decay on and off: whole frames compared. ../../tools/mr.cpp is the runner, linked with Mesen's core as nx.cpp is
import subprocess,os,shutil,sys
B=os.path.dirname(os.path.abspath(__file__))+'/../build/'; X='CSW24'; rom=sys.argv[1]; sym=rom.replace('.nes','.sym'); W='/private/tmp/claude-501/nes/play-home/'
A,b,S,T,U,D,L,R=128,64,32,16,8,4,2,1
SC={'game':('p0.dark',['150','150:%d'%A,'60:%d'%T,'60:%d'%U,'60:%d'%U,'100:%d'%A,'60:%d'%D,'150:%d'%A,'60:%d'%b,'60:%d'%b,'60:%d'%R]),'summary':('p3.dark',['150','300:%d'%A,'400:%d'%A,'100:%d'%D,'300:%d'%A,'200:%d'%R,'200:%d'%R,'200:%d'%b])}
def run(n,dec):
    ram,s=SC[n]; h=W+n+dec; shutil.rmtree(h,1); os.makedirs(h+'/Saves'); 
    nm=os.path.basename(rom)[:-4]; shutil.copy(B+ram,h+'/Saves/'+nm+'.sav')
    e=dict(os.environ,NXHOME=h,FR=h+'/fr',ZERO='1'); 
    if dec=='1': e['DECAY']='1'
    r=subprocess.run(['perl','-e','alarm 100; exec @ARGV','/private/tmp/claude-501/nes/check/m/mr_'+X,rom,sym,'script',*s],env=e,capture_output=True,text=True); print(n,dec,r.stdout.strip()[-200:]); return h+'/fr'
N=61440*2
for n in SC:
    f,g=[open(run(n,d),'rb').read() for d in '01']; k=min(len(f),len(g))//N; d=[sum(a!=b for a,b in zip(f[i*N:i*N+N:2],g[i*N:i*N+N:2])) if f[i*N:i*N+N]!=g[i*N:i*N+N] else 0 for i in range(k)]; print(n,k,'frames,',sum(x>0 for x in d),'differ, at most',max(d),'points')
    for d_ in '01': os.remove(W+n+d_+'/fr')
