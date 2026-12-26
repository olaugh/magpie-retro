"""adfget.py ADF NAME OUT: a file from an OFS disk, looked for by its header block"""
import struct,sys
b=open(sys.argv[1],'rb').read(); n=sys.argv[2].encode()
for k in range(2,len(b)//512):
    h=b[k*512:k*512+512]
    if struct.unpack('>I',h[:4])[0]==2 and struct.unpack('>i',h[508:])[0]==-3 and h[433:433+h[432]].lower()==n.lower() and struct.unpack('>I',h[4:8])[0]==k:
        size=struct.unpack('>I',h[324:328])[0]; d=struct.unpack('>I',h[16:20])[0]; o=b''
        while d: q=b[d*512:d*512+512]; l,d=struct.unpack('>II',q[12:20]); o+=q[24:24+l]
        if len(o)==size: open(sys.argv[3],'wb').write(o); print(n.decode(),size,'bytes'); sys.exit(0)
sys.exit('not there')
