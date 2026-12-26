# tv.py OUT.png N A.png [B.png ...]: pictures of tools/ng as a television shows them: 304 of the 320 columns, a pixel 45/44 as wide as high; N times as large, N pictures... side by side two in a row
import sys, zlib, struct
def rd(f):
    b = open(f, 'rb').read(); i = 8; z = b''
    while i < len(b):
        n, = struct.unpack('>I', b[i:i + 4]); t = b[i + 4:i + 8]
        if t == b'IHDR': w, h = struct.unpack('>II', b[i + 8:i + 16])
        if t == b'IDAT': z += b[i + 8:i + 8 + n]
        i += 12 + n
    r = zlib.decompress(z); return w, h, [r[y * (w * 3 + 1) + 1:(y + 1) * (w * 3 + 1)] for y in range(h)]
out, k, fs = sys.argv[1], int(sys.argv[2]), sys.argv[3:]; cols = min(2, len(fs)); W = round(304 * 45 / 44 * k); gap = 8; rows = []
mp = [(8 + int(x * 304 / W)) * 3 for x in range(W)]
for a in range(0, len(fs), cols):
    im = [rd(f)[2] for f in fs[a:a + cols]]
    for y in range(224 * k):
        l = b''
        for i in range(cols): r = im[i][y // k] if i < len(im) else None; l += (b'' if not i else b'\x80' * (3 * gap)) + (b''.join(r[m:m + 3] for m in mp) if r else b'\x80' * (3 * W))
        rows.append(b'\0' + l)
    if a + cols < len(fs): rows += [b'\0' + b'\x80' * len(l)] * gap
TW = (len(rows[0]) - 1) // 3
ch = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
open(out, 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', TW, len(rows), 8, 2, 0, 0, 0)) + ch(b'IDAT', zlib.compress(b''.join(rows), 6)) + ch(b'IEND', b''))
