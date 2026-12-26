#!/usr/bin/env python3
"""Reads a .tns with its own parser, the way Ndless's loader does, and checks it against the linker: loaded at address B, relocated, it must be
byte for byte what the linker makes when told to link at B.  checktns.py FILE.tns [B LINKED_AT_B.bin]..."""
import struct, subprocess, sys
f = open(sys.argv[1], 'rb').read()
def need(c, s):
    if not c: raise SystemExit(f'checktns: {sys.argv[1]}: {s}')
u = lambda i: int.from_bytes(f[i:i + 4], 'little')
at = 0
if f[:4] == b'PRG\0':
    at = next((i for i in range(0, min(len(f), 20480) - 7, 4) if f[i:i + 8] == b'Zehn\1\0\0\0'), -1); need(at > 0, 'no Zehn in the first 20 KB')
need(f[at:at + 4] == b'Zehn' and u(at + 4) == 1, 'no Zehn header')
size, nrel, nflag, nextra, alloc, entry = (u(at + i) for i in range(8, 32, 4))
print(f'Zehn at {at}: file {size}, relocations {nrel}, flags {nflag}, extra {nextra}, memory {alloc}, entry {entry:#x}')
need(size == len(f) - at, 'file size'); need(alloc >= size, 'memory smaller than the file'); need(nextra % 4 == 0, 'extra data not in words')
r0 = at + 32; f0 = r0 + 4 * nrel; x0 = f0 + 4 * nflag; code = x0 + nextra; data = f[code:]; mem = alloc - (code - at)
need(entry < len(data) and entry % 4 == 0, 'entry outside')
FLAG = ['oldest version', 'newest version', 'oldest revision', 'newest revision', 'runs on colour', 'runs on clickpad', 'runs on touchpad', 'runs on 32 MB', 'name', 'author', 'program version', 'notice', 'runs on 240x320 panels (CX II)', 'uses lcd_blit']
seen = {}
for i in range(nflag):
    k, v = f[f0 + 4 * i], u(f0 + 4 * i) >> 8; need(k < 14 and k not in seen, f'flag {k}'); seen[k] = v
    if 8 <= k <= 11 and k != 10: need(v < nextra and 0 in f[x0 + v:code], 'string outside'); v = f[x0 + v:f.index(b'\0', x0 + v)].decode()
    print(f'  {FLAG[k]}: {v}')
need(seen.get(12) == 1, 'without flag 12 a CX II starts it in compatibility mode')
rel = []
for i in range(nrel):
    k, v = f[r0 + 4 * i], u(r0 + 4 * i) >> 8; need(k == 0, f'relocation type {k}'); need(v % 4 == 0 and v + 4 <= len(data), f'relocation at {v:#x}'); rel.append(v)
need(rel == sorted(set(rel)), 'relocations twice')
for v in rel: need(u(code + v) <= mem, f'word at {v:#x} points outside the program: {u(code + v):#x}')
for base, name in zip(sys.argv[2::2], sys.argv[3::2]):
    base = int(base, 0); m = bytearray(data)
    for v in rel: struct.pack_into('<I', m, v, (u(code + v) + base) & 0xFFFFFFFF)
    want = open(name, 'rb').read(); want += bytes(-len(want) % 4)
    bad = next((i for i in range(0, max(len(m), len(want)), 4) if m[i:i + 4] != want[i:i + 4]), None)
    need(bad is None, f'at base {base:#x} the word at {bad or 0:#x} is not what the linker makes'); print(f'  at {base:#x}: the same {len(want)} bytes as linked there')
print('good')
