# jasm.py [-dsp] [-D NAME=VALUE] IN.gas OUT.h NAME: an assembler for the Jaguar's two fast processors, written for this program (Atari's own and its successors were not to be had). One pass collects, a second writes.
# Source: Atari's order, source first: "add r1,r2". "name = r5" names a register, "NAME = expression" a number; "label:"; ".long a,b", ".org address", ".if e / .else / .endif", ".space bytes". ";" begins a remark.
# jr cc,label (15 words away at most); jp cc,label goes anywhere by way of r0. OUT.h: the words as a C array NAME, and a #define for every label that begins with a capital letter.
# It refuses or reports what the chips are known to do wrong (dl/vj/docs/jtrm-errata.md): jumps, movei and indexed stores in a delay slot; an indexed store of a register that was loaded just before
import sys, re
OPS = dict(add=0, addc=1, sub=4, subc=5, neg=8, xor=11, mult=16, imult=17, imultn=18, resmac=19, imacn=20, div=21, abs=22, sh=23, sha=26, ror=28, cmp=30, sat8=32, sat16=33, move=34, moveta=36, movefa=37, mmult=54, mtoi=55, normi=56, nop=57, sat24=62)
OPS['and'] = 9; OPS['or'] = 10; OPS['not'] = 12
QUICK = dict(addq=2, addqt=3, subq=6, subqt=7, btst=13, bset=14, bclr=15, shlq=24, shrq=25, sharq=27, rorq=29, cmpq=31, moveq=35)
ONE = {'neg', 'not', 'abs', 'resmac', 'sat8', 'sat16', 'sat24'}
CC = dict(t=0, ne=1, eq=2, cc=4, hi=5, cs=8, pl=0x14, mi=0x18, gt=0x15)
a = sys.argv[1:]; dsp = False; env = {}
while a[0].startswith('-'):
    if a[0] == '-dsp': dsp = True; a = a[1:]
    else: k, v = a[1].split('='); env[k] = int(v, 0); a = a[2:]
src, out, name = a; env['DSP'] = int(dsp); regs = {'r%d' % i: i for i in range(32)}
longer = set()
lines = [l.split(';')[0].rstrip() for l in open(src)]; bad = 0
def fail(n, s):
    global bad; print('%s:%d: %s   | %s' % (src, n + 1, s, lines[n].strip())); bad += 1
def val(e, n, final):
    try: return eval(re.sub(r'\$([0-9A-Fa-f]+)', r'0x\1', e).replace('/', '//'), {'__builtins__': {}}, env)
    except NameError:
        if final: fail(n, 'unknown name in ' + e)
        return 0
def run(final):
    pc = 0; org = None; w = {}; skip = []; prev = None; loaded = {}; count = 0
    far = False
    def emit(v):
        nonlocal pc
        w[pc] = v & 0xFFFF; pc += 2
    for n, l in enumerate(lines):
        s = l.strip()
        m = re.match(r'\.(if|else|endif)\b\s*(.*)', s)
        if m:
            if m[1] == 'if': skip.append(not val(m[2], n, True))
            elif m[1] == 'else': skip[-1] = not skip[-1]
            else: skip.pop()
            continue
        if any(skip) or not s: continue
        m = re.match(r'(\w+)\s*=\s*(.+)$', s)
        if m:
            if m[2] in regs: regs[m[1]] = regs[m[2]]
            else: env[m[1]] = val(m[2], n, final)
            continue
        m = re.match(r'(\w+):\s*(.*)$', s)
        if m:
            if not final and m[1] in env: fail(n, 'twice: ' + m[1])
            env[m[1]] = pc; s = m[2]; loaded = {}
            if not s: continue
        m = re.match(r'(\.?\w+)\s*(.*)$', s); op, rest = m[1], m[2]; args = [x.strip() for x in re.split(r',(?![^(]*\))', rest)] if rest else []
        if op == '.org': pc = val(rest, n, final); org = pc if org is None else org; continue
        if op == '.check':
            if final and pc > val(rest, n, final): fail(n, '%d bytes too long' % (pc - val(rest, n, final)))
            continue
        if op == '.space': pc += val(rest, n, final); continue
        if op == '.long':
            for x in args: v = val(x, n, final) & 0xFFFFFFFF; emit(v >> 16); emit(v)
            continue
        def R(x):
            if x not in regs: fail(n, 'no register: ' + x); return 0
            return regs[x]
        slot = prev in ('jr', 'jump', 'jp'); count += 1
        def code(o, x, y): emit(o << 10 | (x & 31) << 5 | y & 31)
        if slot and op in ('jr', 'jump', 'jp', 'movei'): fail(n, 'not in a delay slot')
        ld = None
        if dsp and op in ('loadp', 'storep', 'load', 'store'):      # the DSP: r1, called HID, is what the high data register is to the other
            x, y = args if op[0] == 'l' else args[::-1]
            if x == '(HID)': op = 'move'; args = ['r1', y] if s[0] == 'l' else [y, 'r1']
            elif op[-1] == 'p':
                b = R(x.strip('()')); g = 41 if s[0] == 'l' else 47
                if slot: fail(n, 'four instructions in a delay slot')
                code(g, b, 1); code(3, 4, b); code(g, b, R(y)); code(7, 4, b); prev = op; continue
        if op == 'jr' and n in longer: op = 'jp'
        if op in ('jr', 'jp', 'jump'):
            c = CC[args[0]] if len(args) > 1 else 0; t = args[-1]
            if op == 'jump': code(52, R(t.strip('()')), c)
            elif op == 'jr':
                d = (val(t, n, final) - (pc + 2)) // 2
                if final and not -16 <= d <= 15:
                    if dsp: longer.add(n); far = True
                    else: fail(n, 'too far: %d words' % d)
                code(53, d, c)
            else: v = val(t, n, final); emit(38 << 10); emit(v); emit(v >> 16); code(52, 0, c)
        elif op == 'movei': v = val(args[0].lstrip('#'), n, final); code(38, 0, R(args[1])); emit(v); emit(v >> 16)
        elif op in ('load', 'loadb', 'loadw', 'loadp'):
            m = re.match(r'\((\w+)(?:\s*\+\s*(.+))?\)$', args[0]); d = R(args[1]); ld = d
            if m[2]:
                b = R(m[1])
                if b not in (14, 15) or op != 'load': fail(n, 'only r14 and r15 have an index')
                if m[2] in regs: code(58 + b - 14, R(m[2]), d)
                else:
                    k = val(m[2], n, final)
                    if final and (k & 3 or not 4 <= k <= 128): fail(n, 'index %d' % k)
                    code(43 + b - 14, k >> 2, d)
            else: code(dict(loadb=39, loadw=40, load=41, loadp=42)[op], R(m[1]), d)
            if op == 'loadp' and dsp: fail(n, 'the DSP has no loadp')
        elif op in ('store', 'storeb', 'storew', 'storep'):
            m = re.match(r'\((\w+)(?:\s*\+\s*(.+))?\)$', args[1]); d = R(args[0])
            if m[2]:
                b = R(m[1])
                if slot: fail(n, 'an indexed store in a delay slot')
                if d in loaded and count - loaded[d] < 5: fail(n, 'indexed store of a register just loaded')
                if m[2] in regs: code(60 + b - 14, R(m[2]), d)
                else:
                    k = val(m[2], n, final)
                    if final and (k & 3 or not 4 <= k <= 128): fail(n, 'index %d' % k)
                    code(49 + b - 14, k >> 2, d)
            else: code(dict(storeb=45, storew=46, store=47, storep=48)[op], R(m[1]), d)
        elif op == 'nop': code(57, 0, 0)
        elif op == 'move' and args[0] == 'pc': code(51, 0, R(args[1]))
        elif op in ONE: code(OPS[op], 0, R(args[0])); ld = -1 - R(args[0])
        elif op in OPS: code(OPS[op], R(args[0]), R(args[1])); ld = -1 - R(args[1]) if op not in ('cmp', 'moveta') else None
        elif op in QUICK:
            k = val(args[0].lstrip('#'), n, final); lo, hi = {'cmpq': (-16, 15), 'btst': (0, 31), 'bset': (0, 31), 'bclr': (0, 31), 'moveq': (0, 31)}.get(op, (1, 32))
            if not lo <= k <= hi: fail(n, 'number %d' % k)
            code(QUICK[op], 32 - k if op == 'shlq' else k, R(args[1])); ld = -1 - R(args[1]) if op not in ('btst', 'cmpq') else None
        else: fail(n, 'what is ' + op)
        if ld is not None:
            if ld >= 0: loaded[ld] = count
            else: loaded.pop(-1 - ld, None)
        prev = op
    return org, w, far
def keep(): return {k: v for k, v in env.items()}
first = keep()
while True:
    env.clear(); env.update(first); run(False); org, w, far = run(True)
    if not far: break
if bad: sys.exit(1)
top = max(w) + 2
if top > env.get('LIMIT', 1 << 32): sys.exit('%s: %d bytes too long' % (src, top - env['LIMIT']))
b = [w.get(i, 0) for i in range(org, top, 2)]
if len(b) & 1: b.append(0)
o = '/* made by tools/jasm.py from %s */\n#define %s_ORG 0x%XUL\n' % (src, name, org) + ''.join('#define %s_%s 0x%XUL\n' % (name, k, v) for k, v in env.items() if k[0].isupper() and isinstance(v, int) and org <= v < org + 0x2000)
o += 'static const unsigned long %s[%d] __attribute__((aligned(8))) = {%s};\n' % (name, len(b) // 2, ','.join('0x%X' % (b[i] << 16 | b[i + 1]) for i in range(0, len(b), 2)))
open(out, 'w').write(o); print('%s: %d bytes from %x to %x' % (src, top - org, org, top))
