#!/usr/bin/env python3
"""mkexe.py IN.elf OUT.exe: the PlayStation's program file: a head of 2048 bytes (psx-spx, CDROM File Formats) and the memory from 80010000 on"""
import sys, struct
d = open(sys.argv[1], 'rb').read(); entry, ph = struct.unpack_from('<II', d, 24); n = struct.unpack_from('<H', d, 44)[0]; seg = [struct.unpack_from('<8I', d, ph + 32 * i) for i in range(n)]; seg = [s for s in seg if s[0] == 1 and s[4]]
lo = min(s[2] for s in seg); hi = max(s[2] + s[4] for s in seg); m = bytearray((hi - lo + 2047) & ~2047)
for s in seg: m[s[2] - lo:s[2] - lo + s[4]] = d[s[1]:s[1] + s[4]]
h = bytearray(2048); h[0:8] = b'PS-X EXE'; struct.pack_into('<II', h, 16, entry, 0); struct.pack_into('<II', h, 24, lo, len(m)); struct.pack_into('<II', h, 48, 0x801FFFF0, 0)
open(sys.argv[2], 'wb').write(h + m); print('%s: %d KB from %08x' % (sys.argv[2], len(m) >> 10, lo))
