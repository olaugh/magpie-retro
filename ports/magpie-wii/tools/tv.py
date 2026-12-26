#!/usr/bin/env python3
"""tv.py IN.ppm OUT.png [43] [SCALE [X Y W H]]: the picture as a television shows it: 720 dots across a 16:9 picture (or a 4:3 one), so with dots wider (or narrower) than high; SCALE lines for each line, 2 if not said; X Y W H: only these dots"""
import sys, zlib, struct
d = open(sys.argv[1], 'rb').read().split(b'\n', 1); w, h = map(int, d[0].split()[1:3]); a = d[1]; f = '43' in sys.argv[3:4]; k = [int(x) for x in sys.argv[4 if f else 3:]]; s = k[0] if k else 2; X, Y, cw, ch = k[1:5] if len(k) > 4 else (0, 0, w, h)
ux = 1.1 if f else 23 / 28; W = round(cw / ux * s); m = []
for x in range(W):
    p = (x + .5) * cw / W - .5; i = max(0, min(cw - 2, int(p // 1))); t = max(0, min(1, p - i)); t = max(0, min(1, (t - .5) * 2 + .5)); m.append((i * 3, int(t * 256)))
rows = []
for y in range(Y, Y + ch):
    r = a[(y * w + X) * 3:(y * w + X + cw) * 3]; o = bytearray()
    for i, t in m:
        if t == 0: o += r[i:i + 3]
        elif t == 256: o += r[i + 3:i + 6]
        else: o += bytes(((r[i + c] * (256 - t) + r[i + 3 + c] * t) >> 8) for c in range(3))
    rows += [b'\0' + bytes(o)] * s
c = lambda n, q: struct.pack('>I', len(q)) + n + q + struct.pack('>I', zlib.crc32(n + q))
open(sys.argv[2], 'wb').write(b'\x89PNG\r\n\x1a\n' + c(b'IHDR', struct.pack('>IIBBBBB', W, len(rows), 8, 2, 0, 0, 0)) + c(b'IDAT', zlib.compress(b''.join(rows), 6)) + c(b'IEND', b''))
