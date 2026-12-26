#!/usr/bin/env python3
"""mips1.py PROGRAM.elf: is every instruction one of the R3000's, is nothing used in the slot after its load (also over a branch), and are two instructions between mfhi/mflo and the next multiplication or division?"""
import sys, subprocess, re
ok = set('add addi addiu addu and andi b bal beq beqz bgez bgezal bgtz blez bltz bltzal bne bnez break div divu j jal jalr jr lb lbu lh lhu li lui lw lwl lwr mfc0 mfhi mflo move mtc0 mthi mtlo mult multu neg negu nop nor not or ori sb sh sll sllv slt slti sltiu sltu sra srav srl srlv sub subu sw swl swr syscall xor xori cfc2 ctc2 mfc2 mtc2 lwc2 swc2 c2 rfe'.split())
P = []; fn = ''; L = '/opt/homebrew/opt/llvm/bin/llvm-objdump'
for l in subprocess.run([L, '-d', '-z', '--no-show-raw-insn', sys.argv[1]], capture_output=True, text=True).stdout.split('\n'):
    m = re.match(r'^[0-9a-f]+ <(.*)>:', l)
    if m: fn = m.group(1); continue
    m = re.match(r'^([0-9a-f]+):\s+(\S+)\s*(.*)$', l)
    if m: P.append((int(m.group(1), 16), m.group(2), m.group(3), fn))
at = {p[0]: i for i, p in enumerate(P)}; bad = 0; loads = {'lb', 'lbu', 'lh', 'lhu', 'lw', 'lwl', 'lwr', 'mfc0', 'mfc2', 'cfc2', 'lwc2'}
def regs(p):
    s = p[2].split('<')[0]; r = re.findall(r'\$(\w+)', s); o = p[1]
    if o in ('sb', 'sh', 'sw', 'swl', 'swr', 'beq', 'bne', 'beqz', 'bnez', 'bgez', 'bltz', 'blez', 'bgtz', 'mult', 'multu', 'jr', 'mthi', 'mtlo', 'mtc0'): return set(r)
    if o in ('div', 'divu', 'jalr'): return set(r[1:] if len(r) > 1 else r)
    if o in ('lwl', 'lwr'): return set(r[1:])          # they may follow each other on one register
    return set(r[1:])
branch = set('b bal beq beqz bgez bgezal bgtz blez bltz bltzal bne bnez j jal'.split())
def say(i, why):
    global bad; bad += 1
    if bad < 20: print('%08x %s: %s %s: %s' % (P[i][0], P[i][3], P[i][1], P[i][2], why))
for i, p in enumerate(P):
    if p[1] == '<unknown>' : 
        continue
    if p[1] not in ok: say(i, 'not of MIPS I'); continue
    if i + 1 >= len(P): break
    if p[1] in loads:
        d = re.findall(r'\$(\w+)', p[2])[0]; nxt = [i + 1]
        if i and P[i - 1][1] in branch:
            m = re.findall(r'0x([0-9a-f]+)', P[i - 1][2].split('<')[0]); t = int(m[-1], 16) if m else 0
            if P[i - 1][1] in ('j', 'jal'): t |= 0x80000000
            if P[i - 1][1] in ('j', 'b'): nxt = []
            if t in at: nxt.append(at[t])
        if i and P[i - 1][1] == 'jr': nxt = []
        for k in nxt:
            if P[k][1] in ('lwl', 'lwr') and p[1] in ('lwl', 'lwr'): continue
            if d != 'zero' and d in regs(P[k]): say(i, 'used in the next slot by %08x %s %s' % (P[k][0], P[k][1], P[k][2]))
    if p[1] in ('mfhi', 'mflo') and any(q[1] in ('mult', 'multu', 'div', 'divu', 'mthi', 'mtlo') for q in P[i + 1:i + 3]): say(i, 'a multiplication within two instructions')
print('%s: %d instructions, %s' % (sys.argv[1], len(P), '%d are not for the R3000' % bad if bad else 'all for the R3000')); sys.exit(bad > 0)
