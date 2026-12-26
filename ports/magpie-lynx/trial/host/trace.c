/* trace: games of the 68000's engine (static, full strength, no rated player), and for each search the arcs it reads, in order.
   trace D68 LVS FROM TO OUT. OUT: u32 records; 0xFFFFFFFF blanks turn: a search ends; else an arc's number */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
static u8 *rdf(const char *n, long *z) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); if (fread(b, 1, y, f) != y) exit(1); fclose(f); if (z) *z = y; return b; }
static u8 *lv; u8 *wknow, leaf5 = 1; s16 *leaves; extern u8 *d68; extern u16 *k68; extern u32 wrap68; extern void *pre68;
u32 n_arcs, n_pre, n_test, n_hit, n_lay, n_rec, n_starts, n_span, n_prearcs, n_crarcs;
s16 leafv(u32 i) { return (s16)(lv[i * 2] << 8 | lv[i * 2 + 1]); }
static FILE *o; static int on; void tr(u32 a) { if (on) fwrite(&a, 4, 1, o); }
extern u8 blanks;
int main(int c, char **v) { u8 *b = rdf(v[1], 0); u32 n = b[1] << 16 | b[2] << 8 | b[3], i; int g; d68 = b + 4; k68 = malloc(n * 2); b += 4 + n + (n & 1); for (i = 0; i < n; i++) k68[i] = b[2 * i] << 8 | b[2 * i + 1]; wrap68 = (n + 65535) & 0xFFFF0000u; lv = rdf(v[2], 0);
  { pre68 = malloc(80000); } o = fopen(v[5], "wb");
  for (g = atoi(v[3]); g < atoi(v[4]); g++) { static Play p; game_new(g + 1, 0); while (!G.over) { u32 e[3]; game_ready(); on = 1; wanted = 1; generate(); on = 0; p = top[0]; e[0] = ~0u; e[1] = rk[0]; e[2] = inbag; fwrite(e, 4, 3, o); on = 1; game_commit(&p); on = 0; } }
  fprintf(stderr, "searches done\n"); fclose(o); return 0; }
