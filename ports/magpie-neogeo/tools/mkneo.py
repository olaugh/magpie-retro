# mkneo.py OUT.neo NAME P.bin C.bin S.bin [BANK ...]: the .neo file of NeoSD and Geolith (a header of 4096 bytes, then P, S, M1, V1, V2, C), and with SET=dir the chips' files of a MAME set
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from m1 import m1
out, name, pf, cf, sf = sys.argv[1:6]; rd = lambda f: open(f, 'rb').read()
p = rd(pf); assert len(p) <= 0x100000, 'the fixed ROM is full: %d' % len(p); print('fixed ROM: %d of 1048576 used' % len(p)); p += b'\xff' * (0x100000 - len(p))
for f in sys.argv[6:]: b = rd(f); assert len(b) == 0x100000; p += b
def sw(b): a = bytearray(b); a[0::2], a[1::2] = b[1::2], b[0::2]; return bytes(a)
def pad(b, n): z = n; 
def up(b, least):
    n = least
    while n < len(b): n *= 2
    return b + bytes(n - len(b))
c = up(rd(cf), 0x100000); s = up(rd(sf), 0x20000); m = m1(); v = bytes(0x80000)
h = b'NEO\x01' + struct.pack('<6I', len(p), len(s), len(m), len(v), 0, len(c)) + struct.pack('<4I', 2026, 0, 0, 0x2412) + name.encode().ljust(33, b'\0') + b'MAGPIE'.ljust(17, b'\0')
with open(out, 'wb') as f: f.write(h.ljust(4096, b'\0') + sw(p) + s + m + v + c)
print('%s: P %d KB, S %d, M %d, V %d, C %d; %d KB in all' % (out, *(len(x) // 1024 for x in (p, s, m, v, c)), os.path.getsize(out) // 1024))
if os.environ.get('SET'):
    d = os.environ['SET']; os.makedirs(d, exist_ok=True)
    for n, b in (('2412-p1.p1', sw(p)), ('2412-s1.s1', s), ('2412-m1.m1', m), ('2412-v1.v1', v), ('2412-c1.c1', c[0::2]), ('2412-c2.c2', c[1::2])): open(d + '/' + n, 'wb').write(b)
