#!/usr/bin/env python3
"""mkgraph.py WORDS OUT: writes OUT.dawg (7 bytes a node) and OUT.gaddag (4 bytes a node) for Quackle 0.93-0.97 from a list of words.
The strings of the gaddag are those of Quackle's own gaddagize.cpp; blocks of brothers are shared and stand after all their parents, as
its offsets only go forward."""
import sys
sys.setrecursionlimit(100000)
def graph(strings):
    """minimal automaton from sorted strings of small numbers, 27 the separator, which Quackle wants last among brothers; a block is a tuple of (letter, terminal, child block)"""
    memo, blocks = {(): 0}, [()]
    def close(node):
        k = tuple((l, t, c) for l, t, c in node)
        if k not in memo: memo[k] = len(blocks); blocks.append(k)
        return memo[k]
    path, prev = [[]], ()                       # path[i]: open brothers at depth i, [letter, terminal, child]
    def shut(d):
        while len(path) > d + 1: b = close(path.pop()); path[-1][-1][2] = b
    for s in strings:
        i = 0
        while i < len(prev) and i < len(s) and prev[i] == s[i]: i += 1
        shut(i)
        for l in s[i:]: path[-1].append([l, False, 0]); path.append([])
        path[-2][-1][1] = True; prev = s
    shut(0); return blocks, close(path[0])
def order(blocks, root):
    """parents before children"""
    seen, out, st = set(), [], [(root, 0)]; seen.add(root)
    while st:
        b, i = st.pop()
        if i < len(blocks[b]):
            st.append((b, i + 1)); c = blocks[b][i][2]
            if c and c not in seen: seen.add(c); st.append((c, 0))
        else: out.append(b)
    return out[::-1]
def layout(blocks, root):
    o = order(blocks, root); at, n = {0: 0}, 1
    for b in o: at[b] = n; n += len(blocks[b])
    return o, at, n
words = sorted({w.strip().upper() for w in open(sys.argv[1]) if w.strip().isalpha() and 2 <= len(w.strip()) <= 15}); num = [tuple(ord(c) - 64 for c in w) for w in words]
bl, root = graph(num); o, at, n = layout(bl, root); out = bytearray()
def dn(l, t, last, p): out.extend((p >> 16, p >> 8 & 255, p & 255, l | 32 * t | 64 * last | 128, 0, 0, 0))   # l from 0; 128: also in the smaller list
dn(0, False, True, at[root])
for b in o:
    for i, (l, t, c) in enumerate(bl[b]): dn(l - 1, t, i == len(bl[b]) - 1, at[c])
assert len(out) == 7 * n < 7000000; open(sys.argv[2] + ".dawg", "wb").write(out)
g = sorted({w[:i][::-1] + ((27,) + w[i:] if i < len(w) else ()) for w in num for i in range(1, len(w) + 1)}); bl, root = graph(g); o, at, m = layout(bl, root); out = bytearray(); pos = 0
def gn(l, t, last, p): 
    global pos
    d = p - pos if p else 0; assert 0 <= d < 1 << 24; out.extend((d >> 16, d >> 8 & 255, d & 255, (l + 4 if 0 < l < 27 else 0) | 64 * t | 128 * last)); pos += 1
gn(0, False, True, at[root])
for b in o:
    for i, (l, t, c) in enumerate(bl[b]): gn(l, t, i == len(bl[b]) - 1, at[c])
assert len(out) == 4 * m < 40000000; open(sys.argv[2] + ".gaddag", "wb").write(out); print("%d words, dawg %d nodes, gaddag %d nodes" % (len(words), n, m))
