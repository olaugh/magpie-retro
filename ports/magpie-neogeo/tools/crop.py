# crop.py X Y W H N OUT IN...: that part of every picture, N times as large, one under the other
import sys, zlib, struct
X, Y, W, H, N = map(int, sys.argv[1:6]); out = b''; n = 0
for f in sys.argv[7:]:
    d = open(f, 'rb').read(); i = 8; z = b''
    while i < len(d):
        k, = struct.unpack('>I', d[i:i+4]); t = d[i+4:i+8]
        if t == b'IHDR': w, h = struct.unpack('>II', d[i+8:i+16])
        if t == b'IDAT': z += d[i+8:i+8+k]
        i += 12 + k
    r = zlib.decompress(z)
    for y in range(Y, Y + H): o = y * (w * 3 + 1) + 1; out += (b'\0' + b''.join(r[o+x*3:o+x*3+3] * N for x in range(X, X + W))) * N; n += N
def ch(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
open(sys.argv[6], 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', W * N, n, 8, 2, 0, 0, 0)) + ch(b'IDAT', zlib.compress(out)) + ch(b'IEND', b''))
