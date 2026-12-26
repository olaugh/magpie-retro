/* tiles.c: how many different tiles the screens of src/demo/demo.c need, over every turn of whole games (records of bench.c). -DGG for the Game Gear. tiles REC */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define __sfr static unsigned char
#define __at(x)
#define __asm__(x)
#define main demo_main
#include "../src/demo/demo.c"
#undef main
volatile u16 frames; volatile u8 paused;
static unsigned char set[2000][64]; static int nset;
static int add(int cx, int flips) { unsigned char t[64], f[64]; int i, y, x, k; for (y = 0; y < 8; y++) memcpy(t + y * 8, band + y * W + cx * 8, 8); for (k = 0; k < (flips ? 4 : 1); k++) { for (y = 0; y < 8; y++) for (x = 0; x < 8; x++) f[y * 8 + x] = t[(k & 2 ? 7 - y : y) * 8 + (k & 1 ? 7 - x : x)]; for (i = 0; i < nset; i++) if (!memcmp(set[i], f, 64)) return 0; } memcpy(set[nset++], t, 64); return 1; }
static int count(int x0, int x1, int y0_, int y1, int fl) { nset = 0; for (int b = y0_; b < y1; b += 8) { by = b; screen(); for (int x = x0; x < x1; x++) add(x, fl); } return nset; }
static char bd[15][16], ps[7][20], sc[7][6], mine[6], theirs[6], bagt[12]; static SamplePos P;
static int cmp(const void *a, const void *b) { return *(int *)a - *(int *)b; }
#ifndef N
#define N 600
#endif
int main(int c, char **v) { FILE *f = fopen(v[1], "rb"); unsigned char r[48]; int g = -1, tot[2] = {0}, n = 0, l, w; static int A[2][9000], B[2][9000], F[2][9000]; int nt = 0; P = samplepos[0]; for (int i = 0; i < 15; i++) P.bd[i] = bd[i]; for (int i = 0; i < 7; i++) { P.play[i] = ps[i]; P.sc[i] = sc[i]; } P.mine = mine; P.theirs = theirs; P.bag = bagt; P.crow = 15; P.npend = 0;
  while (fread(r, 48, 1, f)) { if (r[0] != g) { g = r[0]; memset(bd, 0, sizeof bd); for (int i = 0; i < 15; i++) memset(bd[i], '.', 15); memset(ps, 0, sizeof ps); for (int i = 0; i < 7; i++) strcpy(ps[i], "A1 A"); tot[0] = tot[1] = 0; }
    unsigned char *p = r + 5; int s = p[2] | p[3] << 8, sq = p[4], d = p[5], len_ = p[6]; char wd[20] = {0}; tot[r[1] & 1] += s; P.nlast = 0;
    if (d < 2) { for (int i = 0; i < len_; i++) { int q = d ? sq + i * 16 : sq + i, t = p[8 + i]; if (t) { char ch = (t & 0x80 ? 'a' : 'A') + (t & 31) - 1; bd[q >> 4][q & 15] = ch; if (P.nlast < 7) { P.last[P.nlast][0] = q >> 4; P.last[P.nlast++][1] = q & 15; } } wd[i] = bd[q >> 4][q & 15]; } } else strcpy(wd, "ex");
    memmove(ps, ps[1], sizeof ps - 20); memmove(sc, sc[1], sizeof sc - 6); if (d == 0) snprintf(ps[6], 20, "%d%c %s", (sq >> 4) + 1, 'A' + (sq & 15), wd); else snprintf(ps[6], 20, "%c%d %s", 'A' + (sq & 15), (sq >> 4) + 1, wd); snprintf(sc[6], 6, "%d", s); snprintf(mine, 6, "%d", tot[0]); snprintf(theirs, 6, "%d", tot[1]); snprintf(bagt, 12, "%d IN BAG", r[3]);
    if (getenv("BX")) { static int hc[16], mt = 0, big = 0; int k, q; static int nn; lay = getenv("LAY") ? atoi(getenv("LAY")) : 1; setup(); S = &P; bx = atoi(getenv("BX")); byy = atoi(getenv("BY")); if (getenv("SQ")) SQ = atoi(getenv("SQ")); for (cuts = 0; cuts < 9; cuts++) { q = count(0, W / 8, 0, H, 0); if (q <= 448) break; } hc[cuts]++; k = count(0, px / 8, 0, H, 0); if (k > big) big = k; cuts = 0; if (++nn == N) { printf("BX %d BY %d: board most %d; rows of the list cut in how many turns:", bx, byy, big); for (k = 0; k < 10; k++) printf(" %d:%d", k, hc[k]); puts(""); return 0; } continue; }
    for (lay = 0; lay < 2; lay++) { setup(); S = &P; A[lay][nt] = count(0, W / 8, 0, H, 0); F[lay][nt] = count(0, W / 8, 0, H, 1); B[lay][nt] = count(0, px / 8, 0, H, 0); } nt++; }
  for (l = 0; l < 2; l++) { qsort(A[l], nt, 4, cmp); qsort(B[l], nt, 4, cmp); qsort(F[l], nt, 4, cmp); w = 0; for (int i = 0; i < nt; i++) w += A[l][i] > 448; printf("layout %d, %d turns: median %d, 90%% %d, most %d; with turned tiles %d; left of the panel alone most %d; over 448 in %d%%\n", l + 1, nt, A[l][nt / 2], A[l][nt * 9 / 10], A[l][nt - 1], F[l][nt - 1], B[l][nt - 1], w * 100 / nt); } }
