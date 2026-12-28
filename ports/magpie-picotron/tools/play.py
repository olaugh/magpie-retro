# play.py <home dir> <out prefix> <step> ...   runs steps in headless Picotron, writes PNGs at 2x
import sys,subprocess,re,zlib,struct,os,shutil,time
H,O=sys.argv[1:3]; steps=sys.argv[3:]; R=os.path.dirname(os.path.abspath(__file__))+'/../'; g=H+'/drive/game'
os.makedirs(g+'/data',exist_ok=True)
if os.path.isfile(os.environ.get('CART','')): shutil.copy(os.environ['CART'],H+'/drive/magpie.p64')   # CART=<file.p64>: play that cartridge
for f in os.listdir(R+'game'):
    if f.endswith('.lua'): shutil.copy(R+'game/'+f,g)
q=lambda s:'"'+s.replace('\\','\\\\').replace('"','\\"')+'"'
open(H+'/play.lua','w').write((('CART="/magpie.p64" ') if os.environ.get('CART') else '')+'SEED=%s STEPS={%s}\n'%(os.environ.get('SEED','1'),','.join(q(s) for s in steps))+open(R+'tools/play.lua').read())
p=subprocess.Popen(['/Applications/Picotron.app/Contents/MacOS/picotron','-home',H,'-x',H+'/play.lua'],stdout=subprocess.PIPE,stderr=subprocess.STDOUT); t0=time.time()
import threading; k=threading.Timer(float(os.environ.get('CAP','55')),p.kill); k.start()
pal=None;rows=[];name=None
def ch(t,d): return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
for l in p.stdout:
    l=l.decode('latin1').rstrip(); l=re.sub(r'^\[\d+\] ','',l)
    if l.startswith('SHOT '): name=l[5:]; rows=[]
    elif l.startswith('PAL '): pal=[int(x,16) for x in l[4:].split(',') if x]
    elif l.startswith('ROW '):
        rows.append(l[4:])
        if len(rows)==270:
            Z=2; raw=b''
            for r in rows: raw+=(b'\0'+b''.join(struct.pack('>I',pal[int(r[x:x+2],16)&63])[1:]*Z for x in range(0,960,2)))*Z
            open(O+name+'.png','wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',480*Z,270*Z,8,2,0,0,0))+ch(b'IDAT',zlib.compress(raw,9))+ch(b'IEND',b'')); print('wrote',O+name+'.png')
    else: print('%.1f'%(time.time()-t0),l)
    if l=='DONE' or 'error' in l.lower() and 'ror' in l and not l.startswith('PAL'):
        if l=='DONE': break
        time.sleep(.5); p.kill()
p.kill(); k.cancel()
