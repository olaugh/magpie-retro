/* pair WORDSA LVSA WORDSB LVSB FROM TO POOLA: pairs of whole games with the same bag, seats changed: what the player with words and leaves A gains on B. LVS files as mkleaves writes them */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "game.h"
typedef struct { u8 *l[3]; u16 *p[3]; u8 r; u8 *lv; s16 *six; int pool; } Pl; static Pl P[2]; u8 *lvsmem, *LP[3]; u16 *PP[3]; u8 regions; int poolmode; static s16 *six;
static u8 *rdf(const char *n) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); fread(b, 1, y, f); fclose(f); return b; }
static void load(Pl *x, const char *w, const char *lv, int pool) { u8 *b = rdf(w); long p = 2; int r; char nm[300]; x->r = b[0]; for (r = 0; r < x->r; r++) { long k = b[p] | b[p + 1] << 8; if (!k) k = 65536; p += 2; x->l[r] = b + p; x->p[r] = malloc(k * 2); memcpy(x->p[r], b + p + k, k * 2); p += 3 * k; } x->lv = rdf(lv); sprintf(nm, "%s.six", lv); x->six = (s16 *)rdf(nm); x->pool = pool; }
static void use(int v) { Pl *x = P + v; memcpy(LP, x->l, sizeof LP); memcpy(PP, x->p, sizeof PP); regions = x->r; lvsmem = x->lv; six = x->six; poolmode = x->pool; }
s16 leafv(u32 i) { return (s16)(lvsmem[i * 2] << 8 | lvsmem[i * 2 + 1]); }
s16 leave6(const u8 *t, u8 skip) { static u32 c[27][7]; u32 x = 0; int i, j; if (!c[26][6]) for (i = 0; i < 27; i++) for (j = 1; j < 7; j++) { double z = 1; int k; for (k = 0; k < j; k++) z = z * (i + j - 1 - k) / (k + 1); c[i][j] = (u32)(z + .5); } j = 0; for (i = 0; i < 7; i++) if (i != skip) { j++; x += c[t[i]][j]; } return six[x]; }
/* the board's cross sets always come from B's words, the true list; A only searches with its own */
int main(int c, char **v) { int g, a = atoi(v[5]), b = atoi(v[6]), seat; double s = 0, q = 0, n = 0; load(P, v[1], v[2], c > 7 ? atoi(v[7]) : 4); load(P + 1, v[3], v[4], 4);
  for (g = a; g < b; g++) { double x = 0; for (seat = 0; seat < 2; seat++) { static u8 bag[100]; use(1); game_new(g + 1, 0); while (!G.over) { use(G.turn != seat); game_ready(); wanted = 1; generate(); use(1); game_commit(&top[0]); } x += G.score[seat] - G.score[1 - seat]; } x /= 2; s += x; q += x * x; n++; }
  printf("%.0f pairs: %+.2f points a game, +-%.2f (95%%)\n", n, s / n, 1.96 * sqrt((q / n - s * s / n / n) / n)); return 0; }
