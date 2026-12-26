"m.py CMD...: send monitor commands to the machine; 'shot NAME' writes shots/NAME.png; 'type TEXT' types; 'key K' presses; 'click X Y', 'dbl X Y', 'rclick X Y', 'move X Y' in pixels of the screen as it is"
import socket,sys,time,os,subprocess
os.chdir(os.path.dirname(os.path.abspath(__file__))); s=socket.socket(socket.AF_UNIX); s.connect("mon"); s.settimeout(20)
def rd():
    b=b""
    while not b.endswith(b"(qemu) "): b+=s.recv(65536)
    return b
rd()
def c(x): s.sendall(x.encode()+b"\n"); return rd().decode(errors="replace").split("\n",1)[-1].replace("(qemu) ","").strip()
N={" ":"spc","-":"minus",".":"dot","\\":"backslash","/":"slash",":":"shift-semicolon","\n":"ret","_":"shift-minus","=":"equal",",":"comma",'"':"shift-apostrophe","%":"shift-5","&":"shift-7","*":"shift-8","(":"shift-9",")":"shift-0",">":"shift-dot","'":"apostrophe",";":"semicolon","!":"shift-1","?":"shift-slash","+":"shift-equal"}
import json
def size():
    p=os.path.abspath("shots/.size.ppm"); c(f"screendump {p}"); time.sleep(.2); h=open(p,"rb").read(20).split(); os.remove(p); return int(h[1]),int(h[2])
def qmp(evs):
    q=socket.socket(socket.AF_UNIX); q.connect("qmp"); f=q.makefile("rw"); f.readline()
    for cmd in [{"execute":"qmp_capabilities"}]+[{"execute":"input-send-event","arguments":{"events":e}} if isinstance(e,list) else e for e in evs]:
        if isinstance(cmd,float): time.sleep(cmd); continue
        f.write(json.dumps(cmd)+"\n"); f.flush()
        while True:
            r=json.loads(f.readline())
            if "return" in r: break
            if "error" in r: print(r); break
    q.close()
def mouse(x,y,n,b="left"):
    W,H=size(); at=[{"type":"abs","data":{"axis":a,"value":round((v+.5)*32767/m)}} for a,v,m in (("x",x,W),("y",y,H))]
    e=[at,.25]
    for _ in range(n): e+=[[{"type":"btn","data":{"down":True,"button":b}}],.09,[{"type":"btn","data":{"down":False,"button":b}}],.09]
    qmp(e)
for a in sys.argv[1:]:
    w,_,r=a.partition(" ")
    if w=="shot":
        os.makedirs("shots",exist_ok=True); p=os.path.abspath("shots/"+r); c(f"screendump {p}.ppm"); time.sleep(.3); subprocess.run(["ffmpeg","-v","error","-y","-i",p+".ppm",p+".png"]); os.remove(p+".ppm")
    elif w=="type":
        for ch in r: c("sendkey "+(N.get(ch) or ("shift-"+ch.lower() if ch.isupper() else ch))); time.sleep(.06)
    elif w in ("click","dbl","rclick","move"):
        x,y=map(int,r.split()[:2]); mouse(x,y,{"click":1,"dbl":2,"rclick":1,"move":0}[w],"right" if w=="rclick" else "left"); time.sleep(.2)
    elif w=="key": c("sendkey "+r); time.sleep(.3)
    elif w=="sleep": time.sleep(float(r))
    else: print(c(a))
