"""cmpeg.py NATIVE OURS..: the endgame against native's exact values: solved, right play value (value is only checked where ours claims to be solved)"""
import sys
nat = {int(l.split()[0]): l.split(None, 2)[1:] for l in open(sys.argv[1])}
for f in sys.argv[2:]:
    n = s = bad = eq = 0; nodes = []
    for l in open(f):
        w = l.split()
        if int(w[0]) not in nat: continue
        n += 1; s += w[3] == '1'; nodes.append(int(w[4])); v = int(nat[int(w[0])][0]); eq += int(w[1]) == v
        if w[3] == '1' and int(w[1]) != v: bad += 1; print('  differs:', l.strip(), '| native', nat[int(w[0])])
    nodes.sort(); print('%s: %d positions, %d solved (%.1f%%), same value %d, solved but different %d, nodes median %d, 90%% %d' % (f, n, s, 100 * s / n, eq, bad, nodes[n // 2], nodes[n * 9 // 10]))
