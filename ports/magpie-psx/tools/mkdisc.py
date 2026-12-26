#!/usr/bin/env python3
"""mkdisc.py OUT.bin PROGRAM.exe NAME=FILE...: a disc image and its .cue. One data track, sectors of 2352 bytes, Mode 2 Form 1, with an ISO 9660 file system: SYSTEM.CNF and PSX.EXE for the BIOS to start, and the files.
The program does not read the directory: sector 23 holds its own list (name of 16 bytes, first sector, size). Sectors 0-15, where a licensed disc has Sony's text and logo, are empty: see README.md, On a real console"""
import sys, struct, os
def lut():
    e = []; f = [0] * 256; b = [0] * 256
    for i in range(256):
        x = i
        for _ in range(8): x = (x >> 1) ^ (0xD8018001 if x & 1 else 0)
        e.append(x); j = (i << 1) ^ (0x11D if i & 0x80 else 0); f[i] = j; b[i ^ j] = i
    return e, f, b
E, F, B = lut()
def ecc(s, major, minor, mult, inc, at):
    size = major * minor
    for m in range(major):
        i = (m >> 1) * mult + (m & 1); a = b = 0
        for _ in range(minor):
            t = s[12 + i]; i += inc
            if i >= size: i -= size
            a ^= t; b ^= t; a = F[a]
        a = B[F[a] ^ b]; s[at + m] = a; s[at + m + major] = a ^ b
bcd = lambda v: v // 10 << 4 | v % 10
def sector(lba, data, last=False):
    s = bytearray(2352); s[0:12] = b'\0' + b'\xff' * 10 + b'\0'; data = data.ljust(2048, b'\0'); sub = bytes([0, 0, 0x89 if last else 8, 0]) * 2; s[16:24] = sub; s[24:2072] = data; x = 0
    for c in s[16:2072]: x = (x >> 8) ^ E[(x ^ c) & 255]
    s[2072:2076] = struct.pack('<I', x); ecc(s, 86, 24, 2, 86, 2076); ecc(s, 52, 43, 86, 88, 2248)      # the checks of Mode 2 are made with the head as zeros
    m = lba + 150; s[12:16] = bytes([bcd(m // 4500), bcd(m // 75 % 60), bcd(m % 75), 2]); return bytes(s)
both16 = lambda v: struct.pack('<H', v) + struct.pack('>H', v); both32 = lambda v: struct.pack('<I', v) + struct.pack('>I', v); date = bytes([125, 12, 25, 12, 0, 0, 0])
def entry(name, at, size, flags=0):
    n = name if isinstance(name, bytes) else name.encode(); pad = b'\0' * (1 - len(n) % 2); xa = struct.pack('>HHH', 0, 0, 0x8D55 if flags else 0x0D55) + b'XA' + bytes(6); return bytes([33 + len(n) + len(pad) + 14, 0]) + both32(at) + both32(size) + date + bytes([flags, 0, 0]) + both16(1) + bytes([len(n)]) + n + pad + xa
out, exe = sys.argv[1:3]; files = [a.split('=') for a in sys.argv[3:]]; body = {}; at = 24; table = b''; listing = []
cnf = b'BOOT = cdrom:\\PSX.EXE;1\r\nTCB = 4\r\nEVENT = 10\r\nSTACK = 801FFFF0\r\n'
for n, d in [('PSX.EXE', open(exe, 'rb').read()), ('SYSTEM.CNF', cnf)] + [(n, open(f, 'rb').read()) for n, f in files]:
    k = (len(d) + 2047) // 2048
    for i in range(k): body[at + i] = d[i * 2048:i * 2048 + 2048]
    listing.append((n if '.' in n else n + '.DAT', at, len(d))); table += n.encode().ljust(16, b'\0') + struct.pack('<IIII', at, len(d), 0, 0) if n not in ('PSX.EXE', 'SYSTEM.CNF') else b''; at += k
end = at + 150          # some readers want room at the end
root = entry(b'\0', 22, 2048, 2) + entry(b'\1', 22, 2048, 2)
for n, a, z in sorted(listing): root += entry(n + ';1', a, z)
assert len(root) <= 2048; path = struct.pack('<BBIHBB', 1, 0, 22, 1, 0, 0); pathb = struct.pack('>BBIHBB', 1, 0, 22, 1, 0, 0)
v = bytearray(2048); v[0:7] = b'\1CD001\1'; v[8:40] = b'PLAYSTATION'.ljust(32); v[40:72] = b'MAGPIE'.ljust(32); v[80:88] = both32(end); v[120:124] = both16(1); v[124:128] = both16(1); v[128:132] = both16(2048); v[132:140] = both32(10); v[140:144] = struct.pack('<I', 18); v[148:152] = struct.pack('>I', 19); v[156:190] = entry(b'\0', 22, 2048, 2)[:34]; v[156] = 34
v[190:813] = b' ' * 623; v[813:881] = (b'0' * 16 + b'\0') * 4; v[881] = 1; v[1024:1032] = b'CD-XA001'
body.update({16: bytes(v), 17: b'\xffCD001\1', 18: path, 19: pathb, 22: root, 23: table})
with open(out, 'wb') as f:
    for i in range(end): f.write(sector(i, body.get(i, b'')))
open(out[:-4] + '.cue', 'w').write('FILE "%s" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n' % os.path.basename(out)); print('%s: %d sectors, %.1f MB' % (out, end, end * 2352 / 1e6))
