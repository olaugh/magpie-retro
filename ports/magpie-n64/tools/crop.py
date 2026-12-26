#!/usr/bin/env python3
"""crop.py IN.png OUT.png X Y W H SCALE: a piece, enlarged"""
import sys, zlib, struct
a = sys.argv; d = open(a[1], 'rb').read(); i = 8; z = b''
while i < len(d):
    n, t = struct.unpack('>I4s', d[i:i + 8]); b = d[i + 8:i + 8 + n]; i += 12 + n
    if t == b'IHDR': w, h, bd, ct = struct.unpack('>IIBB', b[:10])
    if t == b'IDAT': z += b
c = 3 if ct == 2 else 4; r = zlib.decompress(z); s = w * c; rows = []; prev = bytearray(s)
for y in range(h):
    f = r[y * (s + 1)]; q = bytearray(r[y * (s + 1) + 1:(y + 1) * (s + 1)])
    for x in range(s):
        A = q[x - c] if x >= c else 0; B = prev[x]; C = prev[x - c] if x >= c else 0
        if f == 1: q[x] = q[x] + A & 255
        elif f == 2: q[x] = q[x] + B & 255
        elif f == 3: q[x] = q[x] + (A + B) // 2 & 255
        elif f == 4: p = A + B - C; pa, pb, pc = abs(p - A), abs(p - B), abs(p - C); q[x] = q[x] + (A if pa <= pb and pa <= pc else B if pb <= pc else C) & 255
    rows.append(bytes(q)); prev = q
X, Y, W, H, S = map(int, a[3:8]); o = b''
for y in range(Y, min(Y + H, h)): l = b''.join(rows[y][x * c:x * c + 3] * S for x in range(X, min(X + W, w))); o += (b'\0' + l) * S; ow = len(l) // 3
def ch(t, b): return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b))
open(a[2], 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', ow, len(o) // (ow * 3 + 1), 8, 2, 0, 0, 0)) + ch(b'IDAT', zlib.compress(o)) + ch(b'IEND', b''))
