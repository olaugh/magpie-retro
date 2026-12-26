"settle.py QUIET MAX [size WxH]: returns when the screen has not changed for QUIET s, or has size WxH, or after MAX s; picture in shots/now.png"
import sys,time,hashlib,subprocess,os
os.chdir(os.path.dirname(os.path.abspath(__file__))); q,m=float(sys.argv[1]),float(sys.argv[2]); want=sys.argv[3] if len(sys.argv)>3 else None
t0=time.time(); last=None; since=t0; step=max(1,min(10,q/6))
while time.time()-t0<m:
    subprocess.run([sys.executable,"-I","m.py","shot now"]); b=open("shots/now.png","rb").read(); h=hashlib.md5(b).digest(); sz="%dx%d"%(int.from_bytes(b[16:20],"big"),int.from_bytes(b[20:24],"big"))
    if h!=last: last=h; since=time.time()
    if want and sz==want: print("size",sz); break
    if time.time()-since>=q: print("still",sz); break
    time.sleep(step)
print(round(time.time()-t0),"s",sz)
