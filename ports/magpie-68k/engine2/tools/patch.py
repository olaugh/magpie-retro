# patch.py COMMON/engine.c OUT.c: the engine of the 68000 machines is common/engine.c with the edits below, made here so that the rest follows common/.
# Each text must stand in the file exactly once, or the build stops
import sys
s=open(sys.argv[1]).read()
def cut(a,b,new,what):
    global s
    i=s.find(a); j=s.find(b,i+1)
    if i<0 or j<0 or s.find(a,i+1)>=0: sys.exit('patch.py: "%s" is not where it was: %s'%(a,what))
    s=s[:i]+new+s[j:]
cut('/* ---- word graph ---- */','/* ---- board ---- */','/* ---- word graph ---- */\n#include "words68.h"\n','1. the access to the word graph, and word_ok')
cut('static void cross(u8 d, u8 i)','void board_play(','#include "cross68.h"\n','2. the letters that fit a square')
cut('u8 l, m, i, c, at, z = n < 4 ? n : 4;',' u32 ix;','u8 l, m, i, c, at, z = n < LIKEN ? n : LIKEN;','3. likes: leaves of no more tiles than the table has')
cut('static void record(u8 a, u8 b,','/* ---- bounds:','','4. the search: from here to the bounds, nothing')
i=s.find('#if !defined(SHADOW) || defined(CHECK)'); j=s.find('COLD static void exchanges(void)')
if i<0 or j<i: sys.exit('patch.py: 4. the bounds are not where they were')
s=s[:i]+s[j:]
cut('#ifdef CHECK\n/* The test build','static void search(void) {','','4. the test of the consoles')
cut('static void search(void) {','void generate(void) FAR {','#include "search68.h"\n','4. the search')
a='void rack_set(const u8 *r) FAR {'
if s.count(a)!=1: sys.exit('patch.py: 5. rack_set is not where it was')
s=s.replace(a,'#if defined(HOST) || defined(CHECK68)\n#include "leaves4_c.h"\n#endif\n'+a)       # 5. the leaves from the small table, in C, for the tests
a='u8 let[2][256], csc[2][256], bon[256], onboard;'
if s.count(a)!=1: sys.exit('patch.py: 6. the board is not where it was')
s=s.replace(a,'u8 let[2][256] __attribute__((aligned(4))), csc[2][256] __attribute__((aligned(4))), bon[256], onboard;')      # 6. empty lines are found by longs
open(sys.argv[2],'w').write('/* made by tools/patch.py from common/engine.c: do not edit */\n'+s)
