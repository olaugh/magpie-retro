#!/usr/bin/env python3
"""mkcard.py OUT.mcr KIND [GAME.sav] [john]: a memory card for the emulator, 128 KB. KIND: empty (formatted), blank (never formatted), full (other games' files in all blocks but two), damaged (a line of the directory that does not hold), game (with a saved game of host/mksav.c on it), others (a game of somebody else in block 1, then ours)"""
import sys, struct
out, kind = sys.argv[1:3]; d = bytearray(131072); NAME = b'BAMAGPIE-00002JOHN' if 'john' in sys.argv else b'BAMAGPIE-00001WORDS'
def frame(n, b): b = bytearray(b.ljust(128, b'\0')); x = 0; 
def put(n, b):
    b = bytearray(b.ljust(128, b'\0')); x = 0
    for c in b[:127]: x ^= c
    b[127] = x; d[n * 128:n * 128 + 128] = b
def line(state, size=0, nxt=0xFFFF, name=b''): return struct.pack('<IIH', state, size, nxt) + name
if kind != 'blank':
    put(0, b'MC'); put(63, b'MC')
    for i in range(1, 16): put(i, line(0xA0))
    for i in range(16, 36): put(i, struct.pack('<I', 0xFFFFFFFF) + b'\0\0\0\0\xff\xff')
if kind == 'full':
    for i in range(1, 14): put(i, line(0x51, 8192, 0xFFFF, b'BASLUS-%05dOTHER' % i)); d[i * 8192:i * 8192 + 8192] = bytes([i]) * 8192
if kind == 'damaged': put(3, line(0x51, 8192, 0xFFFF, b'BASLUS-00003OTHER')); d[3 * 128 + 40] ^= 0x10
if kind in ('game', 'others'):
    a = 1
    if kind == 'others': put(1, line(0x51, 8192, 0xFFFF, b'BASLUS-00001OTHER')); d[8192:16384] = b'\x77' * 8192; a = 2
    for i in range(3): put(a + i, line(0x51 + i, 24576 if i == 0 else 0, a + i if i < 2 else 0xFFFF, NAME if i == 0 else b''))
    s = open(sys.argv[3], 'rb').read(); at = a * 8192 + 256 + 0x200; d[at:at + len(s)] = s; d[a * 8192:a * 8192 + 4] = b'SC\x11\x03'
open(out, 'wb').write(d)
