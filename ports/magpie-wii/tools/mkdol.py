"""mkdol.py IN.elf OUT.dol: the console's program format: a header of offsets, addresses and sizes of 7 code and 11 data parts"""
import sys, struct
e = open(sys.argv[1], 'rb').read(); assert e[:6] == b'\x7fELF\x01\x02'
entry, ph = struct.unpack('>II', e[24:32]); n = struct.unpack('>H', e[44:46])[0]; seg = []; bss = (0, 0)
for i in range(n):
    t, off, va, pa, fs, ms, fl, al = struct.unpack('>8I', e[ph + i * 32:ph + i * 32 + 32])
    if t == 1 and fs: seg.append((va, e[off:off + fs] + bytes(-fs % 32)))
    if t == 1 and ms > fs: bss = (va + fs, ms - fs)
assert len(seg) <= 7; off = 256; O = [0] * 18; A = [0] * 18; S = [0] * 18; body = b''
for i, (va, d) in enumerate(seg): assert va % 32 == 0, hex(va); O[i], A[i], S[i] = off + len(body), va, len(d); body += d
open(sys.argv[2], 'wb').write((struct.pack('>54I', *O, *A, *S) + struct.pack('>3I', *bss, entry)).ljust(256, b'\0') + body)
