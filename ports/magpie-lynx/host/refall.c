/* The Mac's engine to compare with: common/'s with the 68000's search (ref/), as one object that shows only ref_ names */
#define HOST
#define MAXTOP 32
#include "../ref/engine.c"
#include "../ref/nerf.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static u8 *lvb; u8 *wknow, leaf5 = 0; s16 *leaves; u32 n_arcs, n_pre, n_test, n_hit, n_lay, n_rec, n_starts, n_span, n_prearcs, n_crarcs;
s16 leafv(u32 i) { return leaves[i]; }
static u8 *rdf(const char *n) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); if (fread(b, 1, y, f) != y) exit(1); fclose(f); return b; }
#include "refall.h"
void leavesx(u8 pool) { leaves4_c(pool); }
void ref_open(const char *d68f, const char *lv4, const char *wk) { u8 *b = rdf(d68f); u32 n = b[1] << 16 | b[2] << 8 | b[3], i; d68 = b + 4; k68 = malloc(n * 2); b += 4 + n + (n & 1); for (i = 0; i < n; i++) k68[i] = b[2 * i] << 8 | b[2 * i + 1]; wrap68 = (n + 65535) & 0xFFFF0000u; b = rdf(lv4); leaves = malloc(62948); for (i = 0; i < 31474; i++) leaves[i] = b[2 * i] << 8 | b[2 * i + 1]; leaves += 10; pre68 = malloc(20 * 6000); wknow = rdf(wk); }
u32 ref_node(u32 a, u8 *l, u8 *acc, u8 *end, u32 *ch) { u8 o = d68[a]; *l = o & 31; *acc = (o & A_ACC) != 0; *end = (o & A_END) != 0; *ch = to(a, o); return a + 1; }
void ref_board(const u8 *l) { int i; Play p; board_clear(); for (i = 0; i < 225; i++) { int r = i / 15, c = i % 15; u8 t = l[r << 4 | c]; if (!t) continue; let[0][r << 4 | c] = t; let[1][c << 4 | r] = t; onboard++; } for (i = 0; i < 256; i++) { cross(0, i); cross(1, i); } (void)p; }
void ref_find(const u8 *rack, const u8 *other, u8 bag, u8 want_, u8 few, u8 level, u16 sd) { int i; for (i = 0; i < 27; i++) orack[i] = other[i]; inbag = bag; nerf = level; nseed = sd; rack_set(rack); wanted = want_; blanks = few; generate(); blanks = 0; nerf = 0; }
int ref_n(void) { return ntop; } const RefPlay *ref_top(int i) { return (const RefPlay *)&top[i]; } s16 ref_leave(const RefPlay *p) { return leave_after((const Play *)p); } u32 ref_cross(int d, int i) { return csc[d][i] == NOCROSS ? ~0u : crs[d][i]; }
u8 ref_check(const u8 *sq, const u8 *tile, u8 n, RefPlay *p) { return check_play(sq, tile, n, (Play *)p); } u8 ref_word(const u8 *w, u8 n) { return word_ok(w, n); }
u32 ref_allowed(void) { return lastallowed; }
