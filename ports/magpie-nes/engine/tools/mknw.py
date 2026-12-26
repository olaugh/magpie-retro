import sys
d=open(sys.argv[1],'rb').read(); n=int.from_bytes(d[:4],'big'); L=d[4:4+n]; p=4+n+(n&1); C=d[p:p+2*n]
# letter byte: low 5 bits the letter, $20 a word ends, $40 child in the next region, $80 last of its list
P=(n+8191)//8192
out=bytearray()
l=bytes((x&31)|(x&32)|((x>>7)<<6)|((x>>6&1)<<7) for x in L).ljust(P*8192,b'\x80')
lo=bytes(C[1::2]).ljust(P*8192,b'\0'); hi=bytes(C[0::2]).ljust(P*8192,b'\0')
open(sys.argv[2],'wb').write(l+lo+hi); print(sys.argv[2],n,'arcs',P,'banks a plane',3*P,'banks',3*P*8192)
