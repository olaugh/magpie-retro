# test/emus.py DICT VMODE GAMES FRAMES: the engine's ROM by itself in three emulators: the same plays? how long? (records of test/play.c in the video RAM)
import subprocess as sp,sys,struct,os
D,vm,g,fr=sys.argv[1:5]; O='/private/tmp/claude-501/tg16/'; os.chdir(os.path.dirname(os.path.abspath(__file__))+'/..'); n='emu_%s_%s'%(D,vm)
r=sp.run(["python3","tools/rom.py",D,"-vmode",vm,"-games",g,"-o",n],capture_output=True,text=True); print(r.stdout.strip()[-40:],r.stderr[-900:]); r.check_returncode()
ps=[(e,sp.Popen([p,'build/%s.pce'%n,fr,'-v',O+n+'.'+e],stdout=sp.PIPE,text=True)) for e,p in (('h6','build/hx'),('mesen',O+'px'),('gearg',O+'gx'))]; R={}
for e,p in ps:
    print(p.communicate()[0].strip()); w=struct.unpack('<32768H',open(O+n+'.'+e,'rb').read()); r=[]; i=0x1000
    while i<0x4A00 and w[i]!=0xFFFF and w[i] in range(8) and (w[i+1] or w[i+3]):
        k,t,x,f=w[i:i+4]; t+=65536*max(0,round((f*263*455/1024-t)/65536)); r.append((k,t,x)); i+=4       # the clock comes round after 9.37 s: the frames say how often
    R[e]=r; print(e,len(r),'records','complete' if w[i]==0xFFFF else 'NOT COMPLETE')
a=R['h6']; m=min(map(len,R.values()))
for e in R: print(e,'plays that differ from h6:',sum(x[0]!=y[0] or x[2]!=y[2] for x,y in zip(a,R[e])))
for k,t in enumerate(('no blank','one blank','two blanks','one in bag','bag empty','sample','sample, blank')):
    q=[i for i in range(m) if a[i][0]==k]
    if q: print('%-14s %3d'%(t,len(q)),*['%s %.3f s (x%.3f)'%(e,sum(R[e][i][1] for i in q)*1024/7159090/len(q),sum(R[e][i][1] for i in q)/max(1,sum(a[i][1] for i in q))) for e in R])
