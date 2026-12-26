# test/texts.py APP.c: every text of common/ that can stand in the corner under the panel, wrapped as neo.c's v_msg does: how many lines at 16 (layout 1) and 19 letters (layout 2). Two are free while hints are shown
import re, sys
s = open(sys.argv[1]).read(); s = re.sub(r'T\(("[^"]*"), "[^"]*"\)', r'\1', s)
t = set()
for m in re.finditer(r'v_msg\((.*?)\);', s): t |= set(re.findall(r'"([^"]+)"', m[1]))
t = {(x, 'phase 0' if 'REVIEW' in x else '') for x in t}
# put together at run time, at their longest: a play is cut at 18 letters by app.c
W = 'M' * 15
t |= {('YOUR TURN. GAME NOT SAVED', ''), (W + ' IS NOT A WORD', ''), ('BLANK IS: W', ''), ('SIMMING TURN 28 TO 100 ITERS', 'summary'), ('10H (ABC)DEFGHIJ  149', 'a play'), ('A8 (Q)UARTERFINALIST  1024', 'a play'), ('H1 OX(Y)PHE(N)BUT(AZ)ONE  1674', 'a play')}
def wrap(m, cols):
    out = []; m = m[:39]
    if len(m) > cols and '  ' in m: a, m = m.split('  '); out = [a[:cols]]      # squeezed by packed()
    while m:
        if out: m = m.lstrip(' ')
        n = 0; i = 0
        while i < len(m) and i <= cols:
            if m[i] == ' ' or i + 1 == len(m):
                if m[i] != ' ' and i < cols: n = i + 1
                elif m[i] == ' ': n = i
            i += 1
        n = n or cols; out.append(m[:n]); m = m[n:]
    return out
bad = 0
for x, why in sorted(t):
    r = [wrap(x, c) for c in (16, 19)]; cut = [any(len(w) > c for w in x.split()) for c in (16, 19)]
    note = ('  (no hints then)' if why == 'phase 0' else '  TOO LONG') if max(map(len, r)) > 2 else ''; bad += 'TOO' in note
    print('%d %d %s%s%s' % (len(r[0]), len(r[1]), x, note, '  one line, squeezed' if any(cut) else ''))
print('%d texts, %d run into the hints' % (len(t), bad)); sys.exit(bad > 0)
