# blocks of one random instruction each (with what it needs around it), every class of ARMv5TE in ARM and Thumb. gen.py SEED N > blocks.s
import random, sys
R = random.Random(int(sys.argv[1])); N = int(sys.argv[2]); out = []; names = []; r = R.randrange
def cond(): return 14 if r(2) else r(15)
def reg(*no):
    while 1:
        x = r(13)
        if x not in no: return x
def block(what, lines): names.append(what); out.append('b%d:' % (len(names) - 1)); out.extend('        ' + l for l in lines)
def arm(what, w, pre=(), post=()): block('%s %08x' % (what, w), [*pre, '.inst 0x%08x' % w, *post, 'bx lr'])
def pcr(p=16): return 15 if r(p) == 0 else reg()
def dp():
    op = r(16); s = 1 if 8 <= op < 12 else r(2); rd = reg() if not 8 <= op < 12 else 0; rn = 0 if op in (13, 15) else pcr(); k = r(3); w = cond() << 28 | op << 21 | s << 20 | rn << 16 | rd << 12
    if k == 0: w |= 1 << 25 | r(4096)
    elif k == 1: w |= r(32) * r(2) << 7 | r(4) << 5 | pcr()
    else: w = w & ~(15 << 16) | (0 if op in (13, 15) else reg()) << 16 | reg() << 8 | r(4) << 5 | 16 | reg()
    arm('data ' + 'and eor sub rsb add adc sbc rsc tst teq cmp cmn orr mov bic mvn'.split()[op], w)
def mul():
    k = r(12); d = reg(); lo = reg(d); m = reg(); s = reg(); c = cond() << 28
    if k == 0: arm('mul', c | r(2) << 20 | d << 16 | s << 8 | 0x90 | m)
    elif k == 1: arm('mla', c | 1 << 21 | r(2) << 20 | d << 16 | reg() << 12 | s << 8 | 0x90 | m)
    elif k < 5: arm('long multiply', c | 1 << 23 | r(8) << 20 | d << 16 | lo << 12 | s << 8 | 0x90 | m)
    else:
        q = r(5); xy = r(4)
        w = [0x1000080 | xy << 5, 0x1200080 | (xy & 2) << 5, 0x12000A0 | (xy & 2) << 5, 0x1400080 | xy << 5, 0x1600080 | xy << 5][q]; arm('halfword multiply', c | w | d << 16 | (0 if q in (2, 4) else lo) << 12 | s << 8 | m)
def dsp():
    k = r(17) // 4; c = cond() << 28
    if k == 4: arm('pld', 0xF550F000 | r(2) << 23 | reg() << 16 | r(4096))
    elif k == 0: arm('clz', c | 0x16F0F10 | reg() << 12 | reg())
    elif k == 1: d = reg(); arm('mrs', c | 0x10F0000 | d << 12, post=['and r%d, r%d, #0xF8000000' % (d, d)])
    elif k == 2: arm('msr', c | (0x128F000 | reg() if r(2) else 0x328F000 | r(16) << 8 | r(256)))
    else: arm('saturating', c | 0x1000050 | r(4) << 21 | reg() << 16 | reg() << 12 | reg())
def base(rn): return ['add r%d, sp, #%d' % (rn, 8 * r(5)) if r(2) else 'sub r%d, sp, #%d' % (rn, 8 * r(5))]
def index(rm, ty, n, al):     # rm so that shifted it is small and aligned
    k = r(8) * al; z = 'mov r%d, #%d' % (rm, k)
    if ty == 0: return ['mov r%d, #%d' % (rm, (k << 8 >> n + 8) if (k >> n << n) == k else 0)]
    if ty in (1, 2): return [z, 'lsl r%d, r%d, #%d' % (rm, rm, n)] if n and n < 26 else [z]
    if n: return [z, 'ror r%d, r%d, #%d' % (rm, rm, 32 - n)]
    return ['mov r%d, #%d' % (rm, 2 * k), 'msr cpsr_f, #0x40000000']
def mem():
    c = cond() << 28; p = r(2); w = r(2) if p else 0; u = r(2); wb = w or not p; rn = reg(); rd = reg(rn) if wb else reg(); rm = reg(rn)
    if r(2):    # words and bytes
        b = r(2); l = r(2); W = c | 1 << 26 | p << 24 | u << 23 | b << 22 | w << 21 | l << 20 | rn << 16 | rd << 12; al = 1 if b else 4; nm = ('ldr' if l else 'str') + ('b' if b else '')
        if r(2): arm(nm, W | r(64) * al % 64, base(rn))
        else: ty = r(4); n = r(32) if r(4) else 0; arm(nm + ' register', W | 1 << 25 | n << 7 | ty << 5 | rm, base(rn) + index(rm, ty, n, al))
    else:
        t = r(6); l, sh = [(0, 1), (0, 2), (0, 3), (1, 1), (1, 2), (1, 3)][t]; al = [2, 8, 8, 2, 1, 2][t]
        if t in (1, 2):
            rd = 2 * r(6)
            while rn in (rd, rd + 1): rn = reg()
            while rm in (rd, rd + 1, rn): rm = reg()
        W = c | p << 24 | u << 23 | w << 21 | l << 20 | rn << 16 | rd << 12 | sh << 5 | 0x90; nm = ['strh', 'ldrd', 'strd', 'ldrh', 'ldrsb', 'ldrsh'][t]
        if r(2): o = r(8) * al; arm(nm, W | 1 << 22 | (o >> 4) << 8 | (o & 15), base(rn))
        else: arm(nm + ' register', W | rm, base(rn) + index(rm, 0, 0, al))
def multi():
    c = cond() << 28; l = r(2); w = r(2); rn = reg(); li = 0
    for i in range(13): li |= r(2) << i
    if w or r(2): li &= ~(1 << rn)
    if w and not l and r(3) == 0: li = (li & -(1 << rn)) | 1 << rn     # stored first: what it was
    if not li: li = 1 << (rn + 1) % 13
    arm('ldm' if l else 'stm', c | 1 << 27 | r(4) << 23 | w << 21 | l << 20 | rn << 16 | li, base(rn))
def swap(): rn = reg(); arm('swp', cond() << 28 | 0x1000090 | (b := r(2)) << 22 | rn << 16 | reg(rn) << 12 | reg(rn), base(rn))
CC = 'eq ne cs cc mi pl vs vc hi ls ge lt gt le'.split() + ['']
def branch():
    k = r(13); c = CC[r(15)]; d = reg(12); e = reg(12, d)
    e1 = 'eor r%d, r%d, #%d' % (d, d, 1 + r(200))
    if k == 0: block('b' + c, ['b%s 1f' % c, e1, '1: add r%d, r%d, #3' % (e, e), 'bx lr'])
    elif k == 1: block('bl' + c, ['mov r12, lr', 'bl%s 1f' % c, e1, '1: sub r%d, lr, r12' % d, 'bx r12'])
    elif k == 2: block('bx' + c, ['bx%s lr' % c, e1, 'bx lr'])
    elif k == 3: block('blx reg', ['mov r12, lr', 'adr r%d, 1f' % e, 'blx%s r%d' % (c, e), e1, '1: sub r%d, lr, r12' % d, 'bx r12'])
    elif k == 4: block('mov pc', ['mov%s pc, lr' % c, e1, 'bx lr'])
    elif k == 5: block('add pc', ['and r%d, r%d, #3' % (d, d), 'add pc, pc, r%d, lsl #2' % d, 'nop', *['add r%d, r%d, #%d' % (e, e, 1 << i) for i in range(4)], 'bx lr'])
    elif k == 6: block('ldr pc, table', ['and r%d, r%d, #3' % (d, d), 'ldr pc, [pc, r%d, lsl #2]' % d, 'nop', *['.word %df' % (i + 1) for i in range(4)], *['%d: add r%d, r%d, #%d' % (i + 1, e, e, 1 << i) for i in range(4)], 'bx lr'])
    elif k == 7: block('ldr pc, stack', ['str lr, [sp, #-8]!', 'ldr%s pc, [sp], #8' % c, e1, 'add sp, sp, #8', 'bx lr'])
    elif k == 8: block('ldm pc', ['push {r%d, r12, lr}' % d, e1, 'pop%s {r%d, r12, pc}' % (c, d), 'pop {r%d, r12, pc}' % d])
    elif k == 9: block('blx to Thumb', ['mov r12, lr', '.p2align 2', 'blx 1f', 'b 2f', '.thumb', 'nop' if r(2) else '.p2align 1', '.thumb_func', '1: add%s r%d, r%d' % ('s', d & 7, d & 7), 'adds r%d, #%d' % (e & 7, r(256)), 'bx lr', '.arm', '.p2align 2', '2: sub r%d, lr, r12' % d, 'bx r12'])
    elif k == 10: block('Thumb bl, blx', ['mov r12, lr', 'adr lr, 1f + 1', 'bx lr', '.thumb', '.p2align 2', '.thumb_func', '1: bl 3f', 'mov r%d, lr' % (d & 7), 'nop' if r(2) else 'adds r0, #1', 'blx 4f', 'mov r%d, lr' % (e & 7), 'bx r12', '.thumb_func', '3: %s r%d, r%d, #%d' % (R.choice(['lsls', 'lsrs', 'asrs']), e & 7, d & 7, 1 + r(31)), 'bx lr', '.arm', '.p2align 2', '4: add r2, r2, #77', 'bx lr'])
    elif k == 11 and c: block('Thumb b' + c, ['mov r12, lr', 'adr lr, 1f + 1', 'bx lr', '.thumb', '.p2align 2', '.thumb_func', '1: b%s 2f' % c, 'adds r%d, #9' % (d & 7), 'b 3f', '2: subs r%d, #5' % (e & 7), 'b 3f', 'movs r0, #1', '3: bx r12', '.arm', '.p2align 2'])
    else: block('literal', ['ldr%s r%d, 1f' % (c, d), 'ldrh%s r%d, 1f' % (c, e), 'adr r12, 1f', 'bx lr', '1: .word 0x%08x' % R.getrandbits(32)])
def thumb():
    lo = lambda: r(8); pre = []; d, s, n = lo(), lo(), lo(); k = r(16); nm = 'Thumb '; post = []
    b = ['add r%d, sp, #%d' % (s, 8 * r(5))]
    if n == s: n = (s + 1) & 7
    if k == 0: h = r(3) << 11 | r(32) << 6 | s << 3 | d; nm += 'shift'
    elif k == 1: h = 0x1800 | r(4) << 9 | n << 6 | s << 3 | d; nm += 'add, sub'
    elif k in (2, 3): h = 0x2000 | r(4) << 11 | d << 8 | r(256); nm += 'immediate'
    elif k in (4, 5, 6): h = 0x4000 | r(16) << 6 | s << 3 | d; nm += 'alu'
    elif k == 7:
        D, S = r(13), r(16)
        if D == 12: D = 11
        if S in (13, 14): S = 15
        if D < 8 and S < 8: S += 8 if S < 5 else 3
        h = 0x4400 | r(3) << 8 | (D & 8) << 4 | S << 3 | D & 7; nm += 'high registers'
    elif k == 8: h = 0x4800 | d << 8 | r(8); nm += 'literal'
    elif k == 9: t = r(8); al = [4, 2, 1, 1, 4, 2, 1, 2][t]; h = 0x5000 | t << 9 | n << 6 | s << 3 | d; pre = b + ['mov r%d, #%d' % (n, r(8) * al)]; nm += 'load, store register'
    elif k == 10: t = r(6); h = [0x6000, 0x6800, 0x7000, 0x7800, 0x8000, 0x8800][t] | r(8) << 6 | s << 3 | d; pre = b; nm += 'load, store'
    elif k == 11: h = 0x9000 | r(2) << 11 | d << 8 | r(16); nm += 'load, store from sp'
    elif k == 12: h = 0xA000 | r(2) << 11 | d << 8 | r(256); nm += 'address'
    elif k == 13: z = r(16); h = 0xB000 | r(2) << 7 | z; nm += 'move sp'
    elif k == 14:
        li = r(256) or 1; l = r(2)
        if not l and li >> s & 1: li &= -(1 << s)
        h = 0xC000 | l << 11 | s << 8 | li; pre = b; nm += 'ldmia, stmia'
    else:
        li = r(256) or 1; e = r(2)
        if r(2): h = 0xB400 | e << 8 | li; nm += 'push'
        else: h = 0xBC00 | li; nm += 'pop'
    post = ['bx r12', '.p2align 2'] + ['.word 0x%08x' % R.getrandbits(32) for _ in range(9)] if k == 8 else ['bx r12', '.p2align 2']
    block('%s %04x' % (nm, h), pre + ['mov r12, lr', 'add lr, pc, #1', 'bx lr', '.thumb'] + ['.inst.n 0x%04x' % h] + post + ['.arm'])
K = [dp] * 7 + [mul] * 3 + [dsp] * 2 + [mem] * 5 + [multi] * 2 + [swap] + [branch] * 3 + [thumb] * 6
for i in range(N): K[r(len(K))]()
print('        .syntax unified\n        .arm\n        .text\n' + '\n'.join(l if l.endswith(':') and l[1:-1].isdigit() else l for l in out))
print('        .section .rodata\n        .globl blocks\n        .globl nblocks\n        .balign 4\nnblocks: .word %d\nblocks:' % N); print('\n'.join('        .word b%d' % i for i in range(N)))
open(sys.argv[3], 'w').write('\n'.join('%d %s' % x for x in enumerate(names)) + '\n')
