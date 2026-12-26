/* Host only: both walks are made without a trace, and counted; what they cost goes to stdout for tools/fit2.py. MODE: 0 forward, 1 the cheaper as it turned out, 2 by the table */
#include <stdio.h>
#include <stdlib.h>
#define CLK2 (n_arcs * 87. + n_test * 45. + n_hit * 200. + n_lay * 436.)
static double lvcost; static double dry(Start *w, u8 g) { double a, x; u32 keep = n_starts, kb = n_back; ck = 1; a = CLK2; x = n_prearcs * 93. + n_pre * 216.; { u8 lv = side[g].levels, k; int fl = side[g].fullup; start_at(w); if (side[g].levels > lv && !getenv("QUIET")) printf("B %d %d %d %d %d %d %.0f\n", GEN.slot[0] & (GEN.slot[0] - 1) ? 1 : 0, g, lv, side[g].levels, 0, 0, n_prearcs * 93. + n_pre * 216. - x); } lvcost = n_prearcs * 93. + n_pre * 216. - x; { char *e = getenv("BETA"); lvcost *= e ? atof(e) : 0; } ck = 0; n_starts = keep; n_back = kb; return CLK2 - a + 4400 + lvcost; }
static int popc(u32 s) { int h = 0; while (s) { s &= s - 1; h++; } return h; }
static int mode = -1; static double tf, tb, tm;
static u8 train(u8 n, u8 c, u8 last, u8 p, u8 lo, u8 q, u8 k, u8 r, u8 j) { static Start w; double a, b; u8 B = GEN.slot[0] & (GEN.slot[0] - 1) ? 1 : 0, i = (n >= 15 ? n - 15 : n) << 4, m; int t; u32 ka = n_arcs, kt = n_test, kh = n_hit, kl = n_lay; if (mode < 0) mode = atoi(getenv("MODE"));
  { extern int replay, ndec; extern u8 dec[]; if (replay) return dec[ndec++]; }
  if (mode == 0) return 0; if (mode == 2) return cost(n, 1, r, j, opens[n][r + 1] - opens[n][lo]) + MARGIN2 < cost(n, 0, q, k, opens[n][last + 1] - opens[n][q]);
  w.sq = i; w.d = n >= 15; from(&w, n, c, last); a = dry(&w, 0); m = opens[n][last + 1] - opens[n][q]; if (m > nrack - k) m = nrack - k; t = let[n >= 15][i | q]; if (!getenv("QUIET")) printf("R %d 0 %d %d %d %d %d %d %.0f\n", B, !t, k, m, t ? t & 31 : popc(crs[n >= 15][i | q] & ALL_LETTERS), side[0].levels, 0, a);
  w.sq = i; w.d = n >= 15; towards(&w, n, p, lo); b = dry(&w, 1); m = opens[n][r + 1] - opens[n][lo]; if (m > nrack - j) m = nrack - j; t = let[n >= 15][i | r]; if (!getenv("QUIET")) printf("R %d 1 %d %d %d %d %d %d %.0f\n", B, !t, j, m, t ? t & 31 : popc(crs[n >= 15][i | r] & ALL_LETTERS), side[1].levels, 0, b);
  n_arcs = ka; n_test = kt; n_hit = kh; n_lay = kl; { char *e = getenv("M"); extern int ndec; extern u8 dec[]; return dec[ndec++] = b * (e ? atof(e) : 1) < a; } }
