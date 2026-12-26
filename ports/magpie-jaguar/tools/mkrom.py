# mkrom.py OUT.j64 PROGRAM.elf WORDSDIR [EXTRA.bin]: the cartridge. $800000 the head, $802000 the program (its loadable parts at their places), $840000 the table of jag/words.h, then for each list its graph at
# 4 bytes an arc linked for the DRAM at GRAPH (jag/hw.h; what engine/open68.c's m68_load would make, as magpie-neogeo/tools/mkbank.py), leaves, the rated players' words. EXTRA (test positions) goes after them,
# its address and length into the table's third line
import sys, struct
GRAPH = 0xBB000
out, prog, wd = sys.argv[1:4]
rom = bytearray(b'\xff' * 0x40000)
# the head: 32 bits wide, the slowest and safest speed, as all cartridges have it; where the program begins. The first kilobyte of a real cartridge holds Atari's signature: this one has none
rom[0x400:0x40C] = struct.pack('>III', 0x04040404, 0x802000, 0)
e = open(prog, 'rb').read()
phoff, = struct.unpack('>I', e[28:32]); phsize, phnum = struct.unpack('>HH', e[42:46]); end = 0
for i in range(phnum):
    t, off, va, pa, fs, ms = struct.unpack('>6I', e[phoff + i * phsize:][:24])
    if t != 1 or not fs: continue
    assert 0x802000 <= pa and pa + fs <= 0x840000, 'a part at %x, %d long' % (pa, fs)
    rom[pa - 0x800000:pa - 0x800000 + fs] = e[off:off + fs]; end = max(end, pa + fs - 0x802000)
rom += bytes(64); tab = 0x40000
def put(b):
    while len(rom) & 7: rom.append(0)
    a = len(rom); rom.extend(b); return 0x800000 + a
new = lambda o: (o & 31) | (o & 0x60) << 1 | (o & 0x80) >> 2
for l, name in enumerate(('NWL23', 'CSW24')):
    d = open(wd + '/' + name + '.d68', 'rb').read(); n, = struct.unpack('>I', d[:4]); by = d[4:4 + n]; k = struct.unpack('>%dH' % n, d[4 + n + (n & 1):][:2 * n]); g = bytearray(4 * n)
    for i in range(n):
        r = i & ~0xFFFF; o = by[i]
        if o & 0x80:
            r += 0x10000
            r = 0 if r >= n else r
        struct.pack_into('>I', g, 4 * i, (new(o) & ~0x20) << 24 | (GRAPH + 4 * (r + k[i])) if k[i] else (new(o) | 0x20) << 24)
    assert len(g) <= 0xAD400, len(g)
    a = put(g), len(g), put(open(wd + '/' + name + '.lvs', 'rb').read()), put(open(wd + '/' + name + '.wk', 'rb').read())
    rom[tab + 16 * l:tab + 16 * l + 16] = struct.pack('>IIII', *a); print(name, '%d arcs; graph %x, leaves %x, know %x' % (n, a[0], a[2], a[3]))
if len(sys.argv) > 4:
    x = open(sys.argv[4], 'rb').read(); a = put(x); rom[tab + 32:tab + 40] = struct.pack('>II', a, len(x))
used = len(rom); size = 0x100000
while size < used: size += 0x100000
rom += b'\xff' * (size - used); assert size <= 0x600000
open(out, 'wb').write(rom); print('%s: %d of %d bytes used, program %d' % (out, used, size, end))
