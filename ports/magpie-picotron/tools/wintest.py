# wintest.py <home dir> [seconds] [cvc]: opens Picotron in a WINDOW on a test home; stops only the process it started
import sys,os,shutil,subprocess,threading,time
H=sys.argv[1]; cap=float(sys.argv[2]) if len(sys.argv)>2 else 60; R=os.path.dirname(os.path.abspath(__file__))+'/../'
d=H+'/drive'; sysd=d+'/appdata/system'; os.makedirs(sysd,exist_ok=True)
open(d+'/wintest.lua','w').write(('CVC=true\n' if 'cvc' in sys.argv else '')+open(R+'tools/wintest.lua').read()); shutil.copy(os.environ.get('CART',R+'carts/magpie-nwl23.p64'),d+'/magpie.p64')
open(sysd+'/startup.lua','w').write('create_process("/wintest.lua")\n')
p=subprocess.Popen(['/Applications/Picotron.app/Contents/MacOS/picotron','-home',H],stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
k=threading.Timer(cap,p.terminate); k.start(); t0=time.time(); print('pid',p.pid)
for l in p.stdout:
    l=l.decode('latin1').rstrip()
    if 'WT ' in l or 'error' in l.lower() or '.lua:' in l: print('%.1f'%(time.time()-t0),l,flush=True)
p.wait(); k.cancel(); os.remove(sysd+'/startup.lua'); print('closed',p.returncode)
