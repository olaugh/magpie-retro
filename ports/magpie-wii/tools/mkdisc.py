"""mkdisc.py OUT.iso LOADER.bin PROGRAM.dol NAME=FILE..: a disc image: header, our loader, the program, the files; a file table for programs that show a disc's contents, and our own list (its place at 0x400).
The words' files are little endian on the Mac; here they are turned: .GR words of four bytes, .LV of two, .WK the first four bytes. NAME=text: the file is that text"""
import sys, struct, array
out, loader, dol, *files = sys.argv[1:]
def turn(name, d):
    if name.endswith('.GR'): a = array.array('I', d); a.byteswap(); return a.tobytes()
    if name.endswith('.LV'): a = array.array('h', d); a.byteswap(); return a.tobytes()
    if name.endswith('.WK'): return d[3::-1] + d[4:]
    return d
F = []
for f in files:
    n, p = f.split('=', 1); F.append((n, turn(n, open(p, 'rb').read()) if '/' in p else p.encode() + bytes(64)))
img = bytearray(0x2440); ld = open(loader, 'rb').read(); img += b'2025/01/01'.ljust(16, b'\0') + struct.pack('>4I', 0x81200000, len(ld), 0, 0) + ld
def put(d, al=2048):
    img.extend(bytes(-len(img) % al)); a = len(img); img.extend(d); img.extend(bytes(-len(d) % 32)); return a
prog = put(open(dol, 'rb').read()); at = [(n, put(d), len(d)) for n, d in F]
lst = put(b''.join(struct.pack('>16s4I', n.encode(), a, s, 0, 0) for n, a, s in at).ljust(24 * 32, b'\0'))
names = b''; ent = b''
for n, a, s in at: ent += struct.pack('>III', len(names), a, s); names += n.encode() + b'\0'
fst = struct.pack('>III', 0x01000000, 0, len(at) + 1) + ent + names; fa = put(fst)
img[0:32] = b'GMGE' + b'00' + bytes(22) + struct.pack('>I', 0xC2339F3D); t = b'MAGPIE'; img[32:32 + len(t)] = t
img[0x400:0x408] = b'MGPI' + struct.pack('>I', lst); img[0x420:0x434] = struct.pack('>5I', prog, fa, len(fst), len(fst), 0x81700000)
img[0x440:0x460] = struct.pack('>8I', 0, 0x01800000, 0, 0, 0, 0, 1, 1)      # the second block: 24 MB; region: America
img += bytes(-len(img) % 32768); open(out, 'wb').write(img)
