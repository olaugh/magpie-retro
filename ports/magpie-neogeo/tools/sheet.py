# sheet.py COLUMNS OUT.png IN.png...: pictures of one size side by side, for looking at
import sys, struct, zlib
def rd(f):
    d = open(f, 'rb').read(); p = 8; z = b''
    while p < len(d):
        l, = struct.unpack('>I', d[p:p + 4]); t = d[p + 4:p + 8]; b = d[p + 8:p + 8 + l]; p += 12 + l
        if t == b'IHDR': w, h = struct.unpack('>II', b[:8])
        if t == b'IDAT': z += b
    r = zlib.decompress(z); s = w * 3 + 1; return w, h, [r[y * s + 1:y * s + s] for y in range(h)]
n = int(sys.argv[1]); P = [rd(f) for f in sys.argv[3:]]; w, h = P[0][:2]; o = b''
for i in range(0, len(P), n):
    for y in range(h): o += b'\0' + b''.join(q[2][y] for q in P[i:i + n]).ljust(w * n * 3, b'\0')
H = len(o) // (w * n * 3 + 1); c = lambda t, b: struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b))
open(sys.argv[2], 'wb').write(b'\x89PNG\r\n\x1a\n' + c(b'IHDR', struct.pack('>IIBBBBB', w * n, H, 8, 2, 0, 0, 0)) + c(b'IDAT', zlib.compress(o, 9)) + c(b'IEND', b''))
