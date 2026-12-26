# timing.py FILE...: ng -mark's output of test/timing.c, in seconds of a 12 MHz 68000. A turn: rack, search, and putting one play on the board
import sys, os
HZ = 12e6
for fn in sys.argv[1:]:
    t = {}; M = []; bad = n = 0; rack = 0; S = {}; WS = 0
    for l in open(fn):
        w = l.split()
        if not l.startswith('MARK'):
            if 'WATCHDOG' in l or 'until' in l: print(fn, l.strip())
            continue
        c, r = int(w[2]), int(w[3]) & 0xFFFFFFFF
        k = r >> 24
        if k == ord('M'): M.append(c)
        elif k == ord('R'): rack = c
        elif k == ord('S'): S.setdefault(r >> 16 & 255, []).append(c / 24); WS = (WS * 31 + (r & 0xFFFF)) & 0xFFFFFFFF
        elif k == ord('P'): n += 1; bad += r >> 15 & 1; ph = r >> 16 & 15; t.setdefault((r >> 20 & 15, 'empty bag' if ph == 4 else 'opening' if ph == 0 else ''), []).append(rack + c)
    m = sum(M) / len(M) / HZ if M else 0
    if n: print('%s: %d searches, %d not the desktop\'s; laying a play %.3f s (worst %.3f)' % (os.path.basename(os.path.dirname(fn)) or fn, n, bad, m, max(M) / HZ))
    for k in sorted(t):
        q = sorted(x / HZ + m for x in t[k]); print('  %d blanks %-10s %4d: mean %.2f median %.2f 95%% %.2f worst %.2f' % (*k, len(q), sum(q) / len(q), q[len(q) // 2], q[len(q) * 95 // 100], q[-1]))
    for k in sorted(S):
        q = sorted(x / HZ for x in S[k]); print('  simulation, 8 plays, 2 plies, %d blanks, %d positions: seconds a sample: mean %.3f median %.3f 95%% %.3f worst %.3f' % (k, len(q), sum(q) / len(q), q[len(q) // 2], q[len(q) * 95 // 100], q[-1]))
    if S: print('  sum of the wins %08x' % WS)
