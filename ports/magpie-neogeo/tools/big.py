# big.py N IN.png OUT.png: a picture N times as large, exactly
import sys, struct, zlib
n = int(sys.argv[1]); d = open(sys.argv[2], 'rb').read(); p = 8; z = b''
while p < len(d):
    l, = struct.unpack('>I', d[p:p + 4]); t = d[p + 4:p + 8]; b = d[p + 8:p + 8 + l]; p += 12 + l
    if t == b'IHDR': w, h = struct.unpack('>II', b[:8])
    if t == b'IDAT': z += b
r = zlib.decompress(z); o = bytearray(); s = w * 3 + 1
for y in range(h):
    a = r[y * s + 1:y * s + s]; q = b'\0' + b''.join(a[3 * x:3 * x + 3] * n for x in range(w)); o += q * n
c = lambda t, b: struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b))
open(sys.argv[3], 'wb').write(b'\x89PNG\r\n\x1a\n' + c(b'IHDR', struct.pack('>IIBBBBB', w * n, h * n, 8, 2, 0, 0, 0)) + c(b'IDAT', zlib.compress(bytes(o), 9)) + c(b'IEND', b''))
