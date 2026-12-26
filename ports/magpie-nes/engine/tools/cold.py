# cold.py build/engine_n.c OUT.c: what stays C on the NES of the engine that patch.py makes. The rest is the assembly's (nes_engine.h, e_*): the word graph, the board, the rack's leaves, the search
import sys
s=open(sys.argv[1]).read()
def cut(a,b,new):
    global s
    i=s.find(a); j=s.find(b,i+1)
    if i<0 or j<0 or s.find(a,i+1)>=0: sys.exit('cold.py: "%s" is not where it was'%a)
    s=s[:i]+new+s[j:]
def sub(a,new,n=1):
    global s
    if s.count(a)!=n: sys.exit('cold.py: "%s" is there %d times'%(a,s.count(a)))
    s=s.replace(a,new)
cut('u8 let[2][256], csc[2][256]','#ifndef FASTARC','#include "nes_engine.h"\nu8 bon[256]; u32 plays_seen, steps; u8 badword[16];\n')
cut('u32 bit[32];','static s16 out_bonus','')
cut('static s16 out_bonus','/* ---- board ---- */','u8 word_ok(const u8 *w, u8 n) FAR { u8 i; if (n < 2) return 0; for (i = 0; i < n; i++) e_wordbuf[i] = w[i]; e_wordlen = n; return e_call(E_WORD_OK); }\n')
cut('  for (i = 0; i < 32; i++) bit[i]','  for (i = 0; i < 256; i++) { r','  sub[0] = sub[1] = 255; e_call(E_CLEAR);\n')
sub('let[0][i] = let[1][i] = 0; csc[0][i] = csc[1][i] = NOCROSS; ','')
sub('{ crs[0][i] = crs[1][i] = ALL_LETTERS; q =','{ q =')
sub('bon[i] = bonq[(u8)(q << 3) | s]; } else crs[0][i] = crs[1][i] = 0; }\n  onboard = 0; }','bon[i] = bonq[(u8)(q << 3) | s]; } } }')
cut('#include "cross_n.h"','/* ---- rack and leaves ---- */','void board_play(const Play *p) FAR { e_play = *p; e_call(E_PLAY); }\nvoid board_stash(u8 save) FAR { e_call(save ? E_STASH : E_BACK); }\n')
cut('#ifndef NOPOOL\n/* The leaves are worth','/* near the end of the bag','void rack_set(const u8 *r) FAR { u8 t; for (t = 0; t < 27; t++) rk[t] = r[t]; e_call(E_RACK); }\n')
cut('static u8 *L, *X;','/* ---- a blank for want','')
cut('u8 blanks; static u8 sub[2]','#define SUBBED','u8 blanks; static s16 like[27];\n')
cut('static void place(Play *q)','static void gen1(u8 more) {','')
sub('if (inbag >= 7 && !more) RUNX;','if (inbag >= 7 && !more) e_call(E_EXCH);')
sub('    RUNS; rmask = all;','    e_call(E_SEARCH); rmask = all;')
sub('rmask |= bit[k[i]]','rmask |= (u32)1 << k[i]'); sub('rmask |= bit[liked()]','rmask |= (u32)1 << liked()'); sub('rmask |= bit[m]','rmask |= (u32)1 << m')
sub('!(crs[d][j] & bit[k & 31])','!e_fits(d, k & 31, j)')
open(sys.argv[2],'w').write('/* made by tools/cold.py: do not edit */\n'+s)
