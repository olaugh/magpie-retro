/* The engine on this machine, for the referee: the 68000 version's own C (engine68.c and the short leaves in C). With FROZEN common/'s engine itself, with the consoles' big graph and all the leaves:
   then the Amiga must have read a .lvs too */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "sim.h"
static u8 *rdf(const char *d, const char *lex, const char *ext, long *z) { char n[600]; long y; u8 *b; FILE *f; snprintf(n, sizeof n, "%s/%s%s", d, lex, ext); f = fopen(n, "rb"); if (!f) { perror(n); exit(3); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); if (fread(b, 1, y, f) != (size_t)y) exit(3); fclose(f); if (z) *z = y; return b; }
#ifdef FROZEN
u8 *lexmem, *lvsmem, *wkmem; void host_open(const char *tab, const char *wk, const char *lex, int full) { (void)tab; if (!full) { puts("the frozen engine needs FULL=1"); exit(3); } lexmem = rdf(wk, lex, ".gen.lex", 0); lvsmem = rdf(wk, lex, ".gen.lvs", 0); wkmem = rdf(wk, lex, ".wk", 0); }
#else
u8 *wknow, leaf5; s16 *leaves; extern u8 *d68; extern u16 *k68; extern u32 wrap68; extern void *pre68; extern s16 lval[128], bestleave[8]; u32 n_arcs, n_pre, n_test, n_hit, n_lay, n_rec, n_starts, n_span, n_prearcs, n_crarcs;
#ifdef ALL
static u8 *lv; s16 leafv(u32 i) { return (s16)(lv[i * 2] << 8 | lv[i * 2 + 1]); }
#else
void leaves4_c(u8 pool); void leavesx(u8 pool) { leaves4_c(pool); }
s16 leafv(u32 i) { if (i > 31463) { puts("a leave of 5"); exit(3); } return leaves[i]; }
#endif
void host_open(const char *tab, const char *wk, const char *lex, int full) { char d[600]; u8 *b; u32 n, i; snprintf(d, sizeof d, "%s/%s", tab, lex); b = rdf(d, lex, ".d68", 0); n = b[1] << 16 | b[2] << 8 | b[3]; d68 = b + 4; k68 = malloc(n * 2); b += 4 + n + (n & 1); for (i = 0; i < n; i++) k68[i] = b[2 * i] << 8 | b[2 * i + 1]; wrap68 = (n + 65535) & 0xFFFF0000u; pre68 = malloc(20 * 6000); wknow = rdf(wk, lex, ".wk", 0);

#ifdef ALL
  (void)i; leaf5 = 1; if (!full) { puts("FULL=1 is wanted"); exit(3); } lv = rdf(d, lex, ".lvs", 0); }
#else
  leaf5 = 0; if (full) { puts("all the leaves: refNWL23all or fz"); exit(3); } { b = rdf(d, lex, ".lv4", 0); leaves = malloc(63000); for (i = 0; i < 31474; i++) leaves[i] = b[2 * i] << 8 | b[2 * i + 1]; leaves += 10; } }
#endif
#endif
