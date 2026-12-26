#!/usr/bin/env python3
"""ELF (linked at 0 with --emit-relocs) to a .tns that Ndless runs: a Zehn file behind a small PRG head.  mktns.py IN.elf OUT.tns --name N [...]
The formats are described in NOTES.md, 1."""
import argparse, struct
a = argparse.ArgumentParser(); a.add_argument('elf'); a.add_argument('out')
a.add_argument('--name', required=True); a.add_argument('--author', default=''); a.add_argument('--notice', default=''); a.add_argument('--version', type=int, default=1)
a.add_argument('--ndless', default='52.2016', help='oldest Ndless: version*10 . revision'); a.add_argument('--bare', action='store_true', help='no PRG head')
o = a.parse_args(); e = open(o.elf, 'rb').read()
def die(s): raise SystemExit('mktns: ' + s)
if e[:7] != b'\x7fELF\1\1\1' or struct.unpack_from('<H', e, 18)[0] != 40: die('not a little endian ARM ELF')
entry, shoff = struct.unpack_from('<I4xI', e, 24); shn, shstr = struct.unpack_from('<HH', e, 48)
sec = [struct.unpack_from('<10I', e, shoff + 40 * i) for i in range(shn)]     # name type flags addr off size link info align entsize
def cstr(b, i): return b[i:b.index(b'\0', i)].decode()
names = e[sec[shstr][4]:][:sec[shstr][5]]
image = bytearray(); end = 0
for s in sorted((s for s in sec if s[2] & 2 and s[5]), key=lambda s: s[3]):
    if s[3] < end: die('sections overlap')
    end = s[3] + s[5]
    if s[1] == 8: continue                                                    # NOBITS
    image += bytes(s[3] - len(image)) + e[s[4]:s[4] + s[5]]
end = max(end, len(image)); image += bytes(-len(image) % 4); end = max((end + 3) & ~3, len(image))
RELATIVE = {1, 3, 10, 28, 29, 30, 40, 42}                                     # branches, REL32, V4BX, PREL31: the same at any address
rel = set()
for s in sec:
    if s[1] == 4 and sec[s[7]][2] & 2: die('RELA relocations')
    if s[1] != 9 or not sec[s[7]][2] & 2: continue
    syms = sec[s[6]]
    for i in range(s[4], s[4] + s[5], 8):
        at, info = struct.unpack_from('<II', e, i); n, value, size, i1, i2, shndx = struct.unpack_from('<IIIBBH', e, syms[4] + 16 * (info >> 8)); t = info & 255
        if t in RELATIVE or shndx == 0xFFF1 or (shndx == 0 and i1 >> 4 == 2): continue    # absolute symbols and undefined weak ones stay
        if shndx == 0 and info >> 8: die('undefined: ' + cstr(e, sec[syms[6]][4] + n))
        if t not in (2, 38): die(f'relocation type {t} at {at:#x}: Zehn only adds the base to words')
        if at & 3 or at >= 1 << 24: die(f'relocation at {at:#x}: must be aligned and below 16 MB')
        rel.add(at)
extra = b''; flags = []
def text(kind, s):
    global extra
    if s: flags.append((kind, len(extra))); extra += s.encode() + b'\0'
ver, rev = map(int, o.ndless.split('.'))
text(8, o.name); text(9, o.author); flags.append((10, o.version)); text(11, o.notice)
flags += [(0, ver), (2, rev), (4, 1), (5, 0), (6, 1), (7, 1), (13, 1), (12, 1)]  # colour, no clickpad, touchpad, 32 MB; lcd_blit used; 240x320 panels: without this no CX II
extra += bytes(-len(extra) % 4)
words = b''.join(struct.pack('<I', k | v << 8) for k, v in [(0, r) for r in sorted(rel)] + flags)
size = 32 + len(words) + len(extra) + len(image)
zehn = struct.pack('<8I', 0x6E68655A, 1, size, len(rel), len(flags), len(extra), size + end - len(image), entry) + words + extra + image
head = b'' if o.bare else struct.pack('<III', 0x00475250, 0xE3A00001, 0xE12FFF1E)   # "PRG", mov r0, #1; bx lr
open(o.out, 'wb').write(head + zehn)
print(f'{o.out}: {len(head) + size} bytes, {end} in memory, {len(rel)} relocations')
