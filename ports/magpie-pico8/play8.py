# play8.py <prefix> <step> ...  drives the real game in headless PICO-8. Steps: l r u d x o (pad), k:c (typed), w:mode (wait), a number (frames), shot:name, p:lua
import sys,subprocess,os,threading,re
from cart import *
from PIL import Image
S=os.environ.get('P8HOME') or os.path.join(os.path.dirname(os.path.abspath(__file__)),'build/home'); O=sys.argv[1]; T=sys.argv[2:]; name='pt%d'%os.getpid()
s=source()
def cut(a,b,new):
    global s
    i=s.index(a); j=s.index(b,i); s=s[:i]+new+s[j:]
M=[t for t in T if t.startswith('m:')]
if not M: cut('function mouse(','function _update()','function mouse() end\n')
elif 0: pass
if os.environ.get('NOREV'): cut('function key(m)','-- drawing','function review() end\n')
if not any(t.startswith('k:') or t.startswith('m:') for t in T): cut('function judge()','function tryplay()','function judge() end\n'); cut('function typed(','function mouse(','function typed() end\n')
if M: cut('function key(m)','-- drawing','function review() end\n'); cut('function typed(','function mouse(','function typed() end\n'); cut('function lst(','function curs(','function lst() end\n')
if M: s=s.replace('stat(34)&1','(MB or 0)').replace('mouse(stat(32),stat(33))','mouse(MX,MY)')
s=s.replace('stat(31)','(K and K[2]==":" and sub(K,3) or "")').replace('dget(i)','1')
P=[t[2:] for t in T if t.startswith('p:')]
code='function btnp(i) for j=0,5 do if(K==sub("lrudox",j+1,j+1))return i and i==j or not i and 1<<j end return not i and 0 end\nfunction fr() _update() _draw() fs=stat(1) flip() K=nil end\n'
s=s.replace('magpie_nwl23','magpie_test'); s=code+s
Q='srand(%s) _init()\n'%os.environ.get('SEED','1')
st=[]
for t in T:
    if t.startswith('p:'): st.append('p:%d'%len([x for x in st if x.startswith('p:')]))
    elif t.startswith('m:'): st+=['m:'+t[2:].replace(',',':'),'n']
    else: st.append(t.replace('\r','\\r').replace('\b','\\b'))
s+='function SNP(l) printh(l) for y=0,127 do local s="ROW " for x=0,127 do s..=sub("0123456789abcdef",pget(x,y)+1,pget(x,y)+1) end printh(s) end end\n'
Q+='for a in all(split("%s","|",false)) do\n local c,v,z=unpack(split(a,":",false))\n if c=="w" then local n=0 while(md~=v and n<3000)n+=1 fr()\n if(n>2999)printh("STUCK "..md)\n elseif c=="shot" then fr() SNP("SHOT "..v)\n'%'|'.join(st)
if M: Q+=' elseif c=="m" then MX,MY,MB=tonum(v),tonum(z),1 fr() MB=0\n'
if P: Q+=' elseif c=="p" then ({'+','.join('function() %s\n end'%p for p in P)+'})[v+1]()\n'
Q+=' elseif tonum(c) then for i=1,c do fr() end\n else K=a fr() end\nend\n'
s+=Q+'printh("mem "..stat(0)) printh"DONE"\n'
make(name,s); c=__import__('tokens').count(s)
if c>8180: print('tokens',c)
if os.environ.get('GEN'): os.rename(HERE+'/build/%s.p8'%name,HERE+'/build/%s.p8'%os.environ['GEN']); sys.exit()  # only make the cartridge, for ../sim8
p=subprocess.Popen([os.environ.get('PICO8','/Applications/PICO-8.app/Contents/MacOS/pico8'),'-home',S,*(['-windowed','1','-width','512','-height','512','-run'] if os.environ.get('WIN') else ['-x']),HERE+'/build/%s.p8'%name],stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
k=threading.Timer(float(os.environ.get('CAP','50')),p.kill); k.start()
P=[0x111d35,0x1d2b53,0x83769c,0xa28879,0x291814,0x49333b,0xc2c3c7,0xfff1e8,0xff004d,0xbe1250,0xffec27,0x754665,0x29adff,0x065ab5,0xff77a8,0xffccaa]; P=[(c>>16,c>>8&255,c&255) for c in P]
rows=[]
for l in p.stdout:
    l=l.decode('latin1').rstrip()
    if l.startswith('SHOT '): nm=l[5:]; rows=[]
    elif l.startswith('ROW '):
        rows.append(l[4:])
        if len(rows)==128: im=Image.new('RGB',(128,128)); im.putdata([P[int(c,16)] for r in rows for c in r]); im.resize((640,640),0).save(O+nm+'.png'); print('shot',nm)
    elif not l.startswith('RUNNING'): print(l,flush=True)
    if 'error' in l or 'too large' in l: threading.Timer(1,p.kill).start()
    if l=='DONE': break
p.kill(); k.cancel(); os.remove(HERE+'/build/%s.p8'%name)
