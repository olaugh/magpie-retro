#!/usr/bin/env python3
"""ppm2png.py IN.ppm OUT.png [X Y W H [SCALE]]"""
import sys, zlib, struct
d = open(sys.argv[1], 'rb').read(); p = d.split(b'\n', 1); w, h = map(int, p[0].split()[1:3]); b = p[1]; a = list(map(int, sys.argv[3:])); x, y, cw, ch = a[:4] if len(a) >= 4 else (0, 0, w, h); s = a[4] if len(a) > 4 else 1
rows = []
for j in range(y, min(y + ch, h)):
    r = b[(j * w + x) * 3:(j * w + min(x + cw, w)) * 3]; r = b''.join(r[i:i + 3] * s for i in range(0, len(r), 3)); rows += [b'\0' + r] * s; n = len(r) // 3
c = lambda t, q: struct.pack('>I', len(q)) + t + q + struct.pack('>I', zlib.crc32(t + q))
open(sys.argv[2], 'wb').write(b'\x89PNG\r\n\x1a\n' + c(b'IHDR', struct.pack('>IIBBBBB', n, len(rows), 8, 2, 0, 0, 0)) + c(b'IDAT', zlib.compress(b''.join(rows), 9)) + c(b'IEND', b''))
