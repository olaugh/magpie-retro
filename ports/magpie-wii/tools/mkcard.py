#!/usr/bin/env python3
"""mkcard.py OUT.raw KIND [GAME.sav] [john] [light flat ..]: a memory card for the emulator, 512 KB (64 sectors of 8 KB, 59 of them for files). KIND: empty (formatted), blank (never formatted), full (other games' files in all but 4),
damaged (both directories broken), half (the newer directory and table broken, the older ones hold), game (a saved game of host/mksav.c on it), others (somebody else's game first, then ours)"""
import sys, struct
out, kind = sys.argv[1:3]; n = 64; d = bytearray(b'\xff' * (n * 8192)); S = 8192; NAME = b'MAGPIE JOHN' if 'john' in sys.argv else b'MAGPIE'
def sums(b):
    w = struct.unpack('>%dH' % (len(b) // 2), b); a = sum(w) & 0xffff; c = sum(0xffff ^ x for x in w) & 0xffff; return struct.pack('>HH', 0 if a == 0xffff else a, 0 if c == 0xffff else c)
def entry(code, name, first, size): return code + b'\xff\x00' + name.ljust(32, b'\0') + struct.pack('>IIHHBBHHHI', 0, 64, 2, 3, 4, 0, first, size, 0xffff, 0)
files = []; bat = [0] * (S // 2); bat[4] = 4
def add(code, name, data):
    first = bat[4] + 1; k = len(data) // S
    for i in range(k): bat[first + i] = first + i + 1 if i < k - 1 else 0xffff
    d[first * S:(first + k) * S] = data; bat[4] = first + k - 1; files.append(entry(code, name, first, k)); return first
if kind == 'full': add(b'GXXE01', b'other', bytes([0x55]) * (S * 55))
if kind in ('others', 'half'): add(b'GXXE01', b'other', bytes([0x77]) * (S * 7))
if kind in ('game', 'others') and len(sys.argv) > 3:
    s = open(sys.argv[3], 'rb').read(); room = 0x1000; im = bytearray(room); struct.pack_into('>I', im, 4, len(s)); im[128:128 + len(s)] = s; t = 0x4D47 + 1
    for c in im: t = (t * 31 + c) & 0xffffffff
    f = bytearray(b'\xff' * (5 * S)); f[0:7] = b'MAGPIE\0'; b = (b'MAGGAM1\0' + struct.pack('>HHI', room, 1, t) + im).ljust(S, b'\0'); f[S:2 * S] = b; add(b'MAGP00', NAME, bytes(f))
if kind != 'blank':
    h = bytearray(b'\xff' * 512); h[0:32] = bytes(32); h[32:38] = struct.pack('>HHH', 0, n // 16, 0); h[508:512] = sums(bytes(h[:508])); d[0:512] = h
    bat[3] = sum(1 for i in range(5, n) if not bat[i])
    for c in (0, 1):
        e = b''.join(files).ljust(127 * 64, b'\xff') + b'\xff' * 58 + struct.pack('>H', c); d[(1 + c) * S:(2 + c) * S] = e + sums(e)
        bat[2] = c; b = struct.pack('>%dH' % (S // 2 - 2), *bat[2:]); d[(3 + c) * S:(4 + c) * S] = sums(b) + b
if kind == 'damaged': d[S + 100] ^= 1; d[2 * S + 100] ^= 1
if kind == 'half': d[2 * S + 3000] ^= 1; d[4 * S + 3000] ^= 1
open(out, 'wb').write(d)
