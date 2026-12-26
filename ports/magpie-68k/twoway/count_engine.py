# count_engine.py COMMON/engine.c OUT.c : the frozen engine with counters of its work, and a hook for every cross check. Nothing else is changed
import sys
s=open(sys.argv[1]).read()
def r(a,b):
    global s
    if s.count(a)!=1: sys.exit('not once: '+a)
    s=s.replace(a,b)
r('strip[c] = t; laid++;','strip[c] = t; laid++; g_lay++;')
r('u8 l, u = used, k; addr ch;\n','u8 l, u = used, k; addr ch; g_node++;\n')
r('while ((t = L[line | c]) != 0) { l = t & 31;','while ((t = L[line | c]) != 0) { l = t & 31; g_thru++;')
r('  crs[d][i] = set; }','  crs[d][i] = set; if (cross_hook) cross_hook(p, a, j, b, set); }')
r('u32 bit[32];','u32 bit[32]; u32 g_lay, g_node, g_thru; void (*cross_hook)(const u8 *p, u8 a, u8 j, u8 b, u32 set);')
open(sys.argv[2],'w').write(s)
