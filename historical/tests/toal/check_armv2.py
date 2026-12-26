"""Decodes every instruction word of an ELF file (read with nm and objcopy, no disassembler) and names any
that an ARM2 does not have, or that a 26-bit program should not use. usage: check_armv2.py CROSS-PREFIX file.elf"""
import collections, struct, subprocess, sys, tempfile

prefix, elf = sys.argv[1:3]
marks = []
for line in subprocess.check_output([prefix + 'nm', '-n', '--special-syms', elf], text=True).splitlines():
    p = line.split()
    if len(p) == 3 and p[2] == '__code_end': code_end = int(p[0], 16)
    if len(p) == 3 and p[2].split('.')[0] in ('$a', '$d', '$t'):
        marks.append((int(p[0], 16), p[2][1]))
with tempfile.NamedTemporaryFile() as t:
    subprocess.check_call([prefix + 'objcopy', '-O', 'binary', '-j', '.ro', elf, t.name])
    image = open(t.name, 'rb').read()
BASE = 0x8000


def later(w):
    """why this word is not ARMv2, or None"""
    if w >> 28 == 15: return 'condition NV'
    if w & 0x0e000000 == 0 and w & 0x90 == 0x90:
        if w & 0x0fc000f0 == 0x90: return None                      # MUL, MLA
        if w & 0x0fb00ff0 == 0x01000090: return 'SWP (ARMv2a)'
        if w & 0x0f8000f0 == 0x00800090: return 'long multiply (v3M)'
        if w & 0x60: return 'halfword or signed load/store (v4)'
        return 'undefined'
    if w & 0x0c000000 == 0 and w & 0x01900000 == 0x01000000: return 'MRS, MSR, BX or CLZ (v3 to v5)'
    if w & 0x0e000010 == 0x06000010: return 'undefined, or media (v6)'
    if w & 0x0e000000 == 0x0c000000 or w & 0x0f000000 == 0x0e000000: return 'coprocessor'
    return None


kinds, bad, kind, i, n = collections.Counter(), [], 'd', 0, 0
swis = collections.Counter()
for off in range(0, code_end - BASE, 4):
    a = BASE + off
    while i < len(marks) and marks[i][0] <= a: kind = marks[i][1]; i += 1
    if kind == 't': bad.append((a, 0, 'Thumb')); continue
    if kind != 'a': continue
    w, = struct.unpack_from('<I', image, off)
    n += 1
    why = later(w)
    if why: bad.append((a, w, why))
    if w & 0x0f000000 == 0x0f000000: swis[w & 0xffffff] += 1
print(f'{elf}: {n} instructions, {len(bad)} that an ARM2 does not have')
for b in bad[:20]: print('  %08x: %08x %s' % b)
names = {0: 'OS_WriteC', 3: 'OS_NewLine', 6: 'OS_Byte', 12: 'OS_GBPB', 13: 'OS_Find', 14: 'OS_ReadLine', 16: 'OS_GetEnv', 17: 'OS_Exit'}
print('  SWIs:', ', '.join(('X' if s & 0x20000 else '') + names.get(s & ~0x20000, hex(s)) for s in sorted(swis)))
sys.exit(1 if bad else 0)
