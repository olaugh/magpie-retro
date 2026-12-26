# bp.py SECONDS ADDR...: log EIP ESP EBP and the return address at each breakpoint (Maven's own addresses)
import socket,sys,time,struct
s=socket.create_connection(('127.0.0.1',3399)); buf=b''
def send(x): s.sendall(b'$'+x+b'#%02x'%(sum(x)&255))
def recv(t=5):
    global buf; s.settimeout(t)
    while True:
        i=buf.find(b'$'); j=buf.find(b'#',i+1)
        if i>=0 and j>=0 and len(buf)>=j+3: p=buf[i+1:j]; buf=buf[j+3:]; s.sendall(b'+'); return p
        buf+=s.recv(65536)
def cmd(x): send(x); return recv()
cmd(b'?'); pts=[int(x,16) for x in sys.argv[2:]]
for a in pts: print(hex(a),cmd(b'Z1,%x,1'%a),flush=True)
end=time.time()+float(sys.argv[1]); n={}
try:
    send(b'c')
    while time.time()<end:
        try: r=recv(max(.1,end-time.time()))
        except (socket.timeout,TimeoutError): break
        g=bytes.fromhex(cmd(b'g').decode()); R=struct.unpack('<10I',g[:40]); eip,esp,ebp=R[8],R[4],R[5]
        n[eip]=n.get(eip,0)+1
        if n[eip]<=12:
            m=cmd(b'm%x,10'%esp).decode(); print('hit',hex(eip),'esp',hex(esp),'ebp',hex(ebp),'stack',[hex(x) for x in struct.unpack('<4I',bytes.fromhex(m))] if len(m)==32 else m,flush=True)
        cmd(b'z1,%x,1'%eip); send(b's'); recv(); cmd(b'Z1,%x,1'%eip); send(b'c')
finally:
    s.sendall(b'\x03'); time.sleep(.3); buf=b''
    for a in pts: send(b'z1,%x,1'%a); time.sleep(.05)
    send(b'D'); time.sleep(.2); print(n)
