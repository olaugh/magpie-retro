/* DESKTOP.md, Points on tiles: a free pixel between letter and number, and between number and the tile's right and lower edge. Looks at the shapes themselves, all 26 letters, board and rack, smooth and in one bit:
   make $(WORK)/touch && $(WORK)/touch [-v]. Smooth: a pixel counts from level 3 of 15 on */
#include <stdio.h>
#include "../dxtiles/dxtiles.c"
#define N 32
static int mask(unsigned char *m, int i) { static u8 r[1][16]; int k, n = 0; for (k = 0; k < 16; k++) r[0][k] = k; memset(m, 0, N * N); shape(m, N, i, r, flat); for (k = 0; k < N * N; k++) n += (m[k] = m[k] > 2); return n; }
int main(int c, char **v) { static u8 a[N * N], b[N * N]; const DxSize *z = dx_size; int bad = 0, sharp, rk, t, x, y, i, j, seen = 0;
  for (sharp = 0; sharp < 2; sharp++) for (rk = 0; rk < 2; rk++) for (t = 1; t < 27; t++) { int w = rk ? z->rw : z->sq, h = rk ? z->rh : z->sq, near = 99, right = 99, low = 99, left = 99, top = 99; dx_opt = sharp ? DX_SHARP : 0;
    if (!mask(a, (rk ? z->rlet : z->let) + t - 1) || !mask(b, (rk ? z->rval : z->val) + dx_points[t])) return 2; seen++;
    for (y = 0; y < N; y++) for (x = 0; x < N; x++) { if (a[y * N + x]) { if (x < left) left = x; if (y < top) top = y; } if (!b[y * N + x]) continue; if (w - 1 - x < right) right = w - 1 - x; if (h - 1 - y < low) low = h - 1 - y; for (j = 0; j < N; j++) for (i = 0; i < N; i++) if (a[j * N + i]) { int dx = x > i ? x - i : i - x, dy = y > j ? y - j : j - y, d = dx > dy ? dx : dy; if (d < near) near = d; } }
    if (near < 2 || right < 1 || low < 1 || left < 1 || top < 1) { bad++; printf("%s %s %c: free pixels %d to the number, %d right, %d below, %d left, %d above\n", rk ? "rack" : "board", sharp ? "one bit" : "smooth", 64 + t, near - 1, right, low, left, top); }
    if (c > 1 && (t == 13 || t == 17 || t == 24 || t == 26)) for (y = 0; y < h; y++) { for (x = 0; x < w; x++) putchar(a[y * N + x] ? '#' : b[y * N + x] ? 'o' : '.'); putchar('\n'); } }
  printf("%d tiles, %d out of rule\n", seen, bad); return bad != 0; }
