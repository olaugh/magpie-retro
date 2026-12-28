# headless.py <seconds> <command...>: runs headless Picotron, prints its lines with times,
# stops at DONE or an error line, or after <seconds>. Exit status 1 unless DONE was seen.
import subprocess,sys,time
cap=float(sys.argv[1]); p=subprocess.Popen(sys.argv[2:],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,bufsize=0)
t0=time.time(); b=b''; ok=False
while time.time()-t0<cap:
    c=p.stdout.read(1)
    if not c: break
    if c==b'\n':
        print('%.2f %s'%(time.time()-t0,b.decode('latin1')),flush=True)
        if b'DONE' in b: ok=True; break
        if b'error' in b.lower(): break
        b=b''
    else: b+=c
p.kill(); sys.exit(0 if ok else 1)
