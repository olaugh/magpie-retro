#!/usr/bin/env python3
"""sheet.py OUT.png COLUMNS A.ppm B.ppm ..: several pictures in one, for a look at many"""
import sys, zlib, struct
out, n = sys.argv[1], int(sys.argv[2]); P = []
for f in sys.argv[3:]:
    d = open(f, 'rb').read(); h, b = d.split(b'\n', 1); w, H = map(int, h.split()[1:3]); P.append((w, H, b))
w, H = P[0][:2]; rows = []
for i in range(0, len(P), n):
    part = P[i:i + n] + [(w, H, bytes(w * H * 3))] * (n - len(P[i:i + n]))
    for y in range(H): rows.append(b'\0' + b''.join(p[2][y * w * 3:(y + 1) * w * 3] for p in part))
c = lambda t, q: struct.pack('>I', len(q)) + t + q + struct.pack('>I', zlib.crc32(t + q))
open(out, 'wb').write(b'\x89PNG\r\n\x1a\n' + c(b'IHDR', struct.pack('>IIBBBBB', w * n, len(rows), 8, 2, 0, 0, 0)) + c(b'IDAT', zlib.compress(b''.join(rows), 6)) + c(b'IEND', b''))
