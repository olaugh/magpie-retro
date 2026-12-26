#!/usr/bin/env python3
"""mkcfg.py OUT [name=value]...: a settings file (shared/files.c, Opt in shared/app.h) for tests and pictures; all else as shipped"""
import struct, sys
N = 'nolabels light nopoints vowels clk level first plies mode lex lower upper sharp raised mark line plain noheat heatply heatseven styled swap spare simtime'.split()
b = bytearray(24); b[7] = 2; b[8] = 255
for a in sys.argv[2:]: n, v = a.split('='); b[N.index(n)] = int(v)
s = 1
for v in b: s = (s * 31 + v) & 65535
open(sys.argv[1], 'wb').write(b'MAGOPT1\0' + struct.pack('<HH', 24, s) + b)
