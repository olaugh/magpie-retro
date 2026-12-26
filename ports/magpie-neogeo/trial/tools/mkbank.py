# mkbank.py LEX.d68 LEX.wk OUT.bin: a megabyte for $200000: the arcs at 4 bytes (what engine/src/open68.c's m68_load makes in memory, made here), and the rated players' table after them
import sys, struct
d = open(sys.argv[1], 'rb').read(); wk = open(sys.argv[2], 'rb').read(); n, = struct.unpack('>I', d[:4]); by = d[4:4 + n]; k = struct.unpack('>%dH' % n, d[4 + n + (n & 1):][:2 * n]); B = 0x200000; out = bytearray(4 * n)
new = lambda o: (o & 31) | (o & 0x60) << 1 | (o & 0x80) >> 2
for i in range(n):
    r = i & ~0xFFFF; o = by[i]
    if o & 0x80: r += 0x10000; r = 0 if r >= n else r
    v = (new(o) & ~0x20) << 24 | (B + 4 * (r + k[i])) if k[i] else (new(o) | 0x20) << 24
    out[4 * i:4 * i + 4] = struct.pack('>I', v)
at = (len(out) + 255) & ~255; out += bytes(at - len(out)) + wk; assert len(out) <= 0xFFFF0, len(out)
print('%s: %d arcs, %d bytes, rated players at %x, %d of 1048576 left' % (sys.argv[1], n, 4 * n, B + at, 0x100000 - len(out)))
open(sys.argv[3], 'wb').write(out + b'\xff' * (0x100000 - len(out)))
