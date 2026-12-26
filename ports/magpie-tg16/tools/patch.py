# patch.py COMMON/engine.c OUT.c: the engine of the NES is common/engine.c with the edits below, made here so that the rest follows common/.
# Each text must stand in the file exactly once, or the build stops
import sys
s=open(sys.argv[1]).read()
def cut(a,b,new,what):
    global s
    i=s.find(a); j=s.find(b,i+1)
    if i<0 or j<0 or s.find(a,i+1)>=0: sys.exit('patch.py: "%s" is not where it was: %s'%(a,what))
    s=s[:i]+new+s[j:]
def sub(a,new,what):
    global s
    if s.count(a)!=1: sys.exit('patch.py: "%s" is not where it was: %s'%(a,what))
    s=s.replace(a,new)
cut('/* ---- word graph ---- */','/* ---- board ---- */','/* ---- word graph ---- */\n#include "words_n.h"\n','1. the access to the word graph, and word_ok')
cut('static void cross(u8 d, u8 i)','void board_play(','#include "cross_n.h"\n','2. the letters that fit a square')
cut('u8 l, m, i, c, at, z = n < 4 ? n : 4;',' u32 ix;','u8 l, m, i, c, at, z = n < 3 ? n : 3;','3. likes: leaves of no more tiles than the table has')
cut('#if !defined(LEAVES) || defined(CHECKL)','#ifndef LEAVES\n','#include "leaves_n.h"\n','4. the small leaves')
cut('static void record(u8 a, u8 b,','/* ---- bounds:','','5. the search: from here to the bounds, nothing')
cut('#ifdef CHECK\n/* The test build','static void search(void) {','','5. the test of the consoles')
i=s.find('#if !defined(SHADOW) || defined(CHECK)'); j=s.find('COLD static void exchanges(void)')
if i<0 or j<i: sys.exit('patch.py: 5. the bounds are not where they were')
s=s[:i]+s[j:]
sub('static u8 used, laid; static u32 anchorset;','static u8 letbits[27], blkbits;','5. the places of a letter\'s tiles in the rack')
cut('static void search(void) {','void generate(void) FAR {','#include "search_n.h"\n#ifndef RUNS\n#define RUNS search()\n#define RUNX exchanges()\n#endif\n','5. the search')
sub('if (inbag >= 7) exchanges();','if (inbag >= 7) RUNX;','6. the assembly instead, or beside')
sub('    search(); rmask = all;','    RUNS; rmask = all;','6. the assembly instead, or beside')
sub('keep[2], m, j;','keep[2], m, j; FEW1','7. two blanks: 12 letters, where nothing else is said')
sub('sub[j] = 255; } rk[0] = b; } }','sub[j] = 255; } rk[0] = b; } FEW2 }','7.')
sub('u8 blanks; static u8 sub[2]','''#ifdef FEW          /* the NES: both blanks as every letter take too long */
#define FEW1 u8 few = blanks; if (b > 1 && !blanks) blanks = FEW;
#define FEW2 blanks = few;
#else
#define FEW1
#define FEW2
#endif
u8 blanks; static u8 sub[2]''','7.')
open(sys.argv[2],'w').write('/* made by tools/patch.py from common/engine.c: do not edit */\n'+s)
