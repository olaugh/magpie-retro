# pixdiff.py A B: where two pictures of the same size differ (box and number of dots)
import sys, zlib, struct
def rd(f):
    d = open(f, 'rb').read(); i = 8; z = b''
    while i < len(d):
        n, = struct.unpack('>I', d[i:i+4]); t = d[i+4:i+8]
        if t == b'IHDR': w, h = struct.unpack('>II', d[i+8:i+16])
        if t == b'IDAT': z += d[i+8:i+8+n]
        i += 12 + n
    return w, h, zlib.decompress(z)
w, h, a = rd(sys.argv[1]); w2, h2, b = rd(sys.argv[2]); p = [(x, y) for y in range(h) for x in range(w) if a[y*(w*3+1)+1+x*3:y*(w*3+1)+4+x*3] != b[y*(w*3+1)+1+x*3:y*(w*3+1)+4+x*3]]
print(sys.argv[2], len(p), 'x %d-%d y %d-%d' % (min(x for x, y in p), max(x for x, y in p), min(y for x, y in p), max(y for x, y in p)) if p else 'same')
