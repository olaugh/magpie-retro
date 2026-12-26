/* runpos GRAPH LVS WK FILE.pos: the positions of the timings on the Mac, one line each: phase kind blanks bag equity expected, then what the search counted */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
static u8 *rdf(const char *n) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); fread(b, 1, y, f); fclose(f); return b; }
u8 *g2; u32 rootF, rootB; extern u32 *sets2; extern void *rest2; static u8 *lv; u8 *wknow, leaf5 = 1; s16 *leaves;
#ifndef PRES
#define PRES 5400
#endif
u32 n_arcs, n_pre, n_test, n_hit, n_lay, n_rec, n_starts, n_back, n_span, n_prearcs, n_crarcs;
s16 leafv(u32 i) { return (s16)(lv[i * 2] << 8 | lv[i * 2 + 1]); }
#define BE(p) ((u32)(p)[0] << 24 | (p)[1] << 16 | (p)[2] << 8 | (p)[3])
int replay, ndec; u8 dec[100000]; static u8 *p; static void rack7(u8 *r) { u8 i; memset(r, 0, 27); for (i = 0; i < 7; i++, p++) if (*p < 27) r[*p]++; }
int main(int c, char **v) { int i, bad = 0; static u8 r[27]; g2 = rdf(v[1]); rootF = BE(g2 + 4); rootB = getenv("ONE") ? 0 : BE(g2 + 8); lv = rdf(v[2]); wknow = rdf(v[3]); sets2 = malloc(8 * (PRES + 9)); rest2 = malloc(2 * 24 * PRES); p = rdf(v[4]);
  for (;;) switch (*p++) { case 0:
#ifdef FINISH
    FINISH
#endif
    if (bad) fprintf(stderr, "%d wrong\n", bad); return bad != 0; case 'N': board_clear(); break;
    case 'M': { static Play q; q.eq = p[0] << 8 | p[1]; q.score = p[2] << 8 | p[3]; q.sq = p[4]; q.dir = p[5]; q.len = p[6]; q.n = p[7]; for (i = 0; i < 16; i++) q.t[i] = p[8 + i]; p += 24; board_play(&q); break; }
    case 'P': { u8 ph = *p++, k = *p++; s16 e; inbag = *p++; rack7(r); rack7(orack); e = p[0] << 8 | p[1]; p += 2; rack_set(r); wanted = 1; ndec = 0; n_arcs = n_pre = n_test = n_hit = n_lay = n_rec = n_starts = n_back = n_span = n_prearcs = 0; if (getenv("HIND")) { ndec = replay = 0; generate(); ndec = 0; replay = 1; n_arcs = n_pre = n_test = n_hit = n_lay = n_rec = n_starts = n_back = n_span = n_prearcs = 0; } generate(); bad += e != top[0].eq;
      printf("%d %d %d %d %d %d  %u %u %u %u %u %u %u %u %u %u\n", ph, k, rk[0], inbag, top[0].eq, e, n_arcs, n_prearcs, n_pre, n_test, n_hit, n_lay, n_rec, n_starts, n_back, n_span); break; }
    default: puts("bad file"); return 1; } }
