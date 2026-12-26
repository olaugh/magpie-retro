"""PNG in and out, 8 bits a channel, without any library; pictures are lists of rows of (r, g, b)"""
import zlib, struct
def save(path, im):
    ck = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d)); raw = b''.join(b'\0' + bytes(v for p in r for v in p) for r in im)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + ck(b'IHDR', struct.pack('>IIBBBBB', len(im[0]), len(im), 8, 2, 0, 0, 0)) + ck(b'IDAT', zlib.compress(raw, 9)) + ck(b'IEND', b''))
def big(im, z): return [r for row in im for r in [[p for p in row for _ in range(z)]] * z]
def load(path):
    d = open(path, 'rb').read(); i = 8; z = b''
    while i < len(d):
        n, = struct.unpack('>I', d[i:i + 4]); t = d[i + 4:i + 8]; b = d[i + 8:i + 8 + n]; i += 12 + n
        if t == b'IHDR': w, h, depth, kind = struct.unpack('>IIBB', b[:10])
        if t == b'IDAT': z += b
    assert depth == 8 and kind in (2, 6); n = 3 if kind == 2 else 4; d = zlib.decompress(z); st = w * n; prev = bytearray(st); im = []
    for y in range(h):
        f = d[y * (st + 1)]; r = bytearray(d[y * (st + 1) + 1:(y + 1) * (st + 1)])
        for x in range(st):
            a = r[x - n] if x >= n else 0; b = prev[x]; c = prev[x - n] if x >= n else 0
            if f == 1: r[x] = (r[x] + a) & 255
            elif f == 2: r[x] = (r[x] + b) & 255
            elif f == 3: r[x] = (r[x] + (a + b >> 1)) & 255
            elif f == 4: p = a + b - c; pa, pb, pc = abs(p - a), abs(p - b), abs(p - c); r[x] = (r[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        prev = r; im.append([tuple(r[x * n:x * n + 3]) for x in range(w)])
    return im
