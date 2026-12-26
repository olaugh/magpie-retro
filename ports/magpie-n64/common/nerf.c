/* Players of a rating: which words they know, how well they judge a play, when they exchange. After MAGPIE's nerfed player
   (branch nerfed-player-poc), whose numbers mkwk.cpp makes into tables. Every draw comes from nseed and what it is about, so the
   order in which the search finds the plays does not matter, and a word overlooked is overlooked at every place. */
#include "engine.h"
#include "platform.h"
#ifdef DICT_CSW24
#include "build/nerf_CSW24.h"
#else
#include "build/nerf_NWL23.h"
#endif
#ifndef NERF_SECOND       /* the same code again, with the other list's tables */
u8 nerf; u16 nseed;
#endif
static s16 bestv, maxeq, xeq, xv; static Play fall, xbest; static u8 any, xany, u; static const s16 *kn, *ge; static u8 h[7];
void nerf_start(void) FAR { bestv = -32000; maxeq = -80; any = xany = 0; kn = KN[nerf - 1]; ge = GE[nerf - 1]; }
/* how well a word is known, 0 best */
static u8 know(const u8 *w, u8 n) { u8 j, i, a = 0, x, r = 0; const u8 *q; u32 k; for (j = 0; j < 7; j++) { x = a; q = w; for (i = n; i; i--) x = P[x ^ *q++]; h[j] = x; a += 37; }
  x = h[6]; for (j = 0; j < 6; j += 2) { k = (u32)(x & WKM) << 16; k |= (u16)h[j] | (u16)h[j + 1] << 8; i = WK_AT(k >> 1); if (h[j] & 1) i >>= 4; r ^= i; x >>= 2; } return r & 15; }
/* the least known word of the play decides, and lends its hash to the draw */
static void weigh(const u8 *w, u8 n, s16 *worst) { u8 k = know(w, n); if ((s16)k > *worst) { *worst = k; u = P[P[h[0] ^ (u8)nseed] ^ h[3]]; u = P[u ^ (u8)(nseed >> 8)]; } }
static u8 missed(const Play *q) { static u8 w[16]; u8 i, j, n, k, s, blank = 0, lo = 255, hi = 0, br = 0; const u8 *l = let[q->dir], *o = let[1 - q->dir]; s16 worst = -1, v = 0;
  j = q->dir ? SWAP(q->sq) : q->sq; for (i = 0; i < q->len; i++) { k = q->t[i]; if (k) { if (k & BLANK) blank = 1; if (lo == 255) lo = i; hi = i; } else k = l[(u8)(j + i)]; w[i] = k & 31; } weigh(w, q->len, &worst);
  for (i = 0; i < q->len; i++) if (q->t[i] && csc[q->dir][(u8)(j + i)] != NOCROSS) { s = SWAP((u8)(j + i)); k = s; while (o[(u8)(k - 1)]) k--; for (n = 0; n < 15; n++, k++) { if (k == s) w[n] = q->t[i] & 31; else if (o[k]) w[n] = o[k] & 31; else break; } weigh(w, n, &worst); v += ge[0]; }
  v += kn[worst]; v += NT[q->n]; if (blank) v += ge[1]; if (q->len > q->n) v += ge[2]; if (q->len <= 2) v += ge[3]; if (q->len >= 7) v += ge[4];
  if (q->len > 8) { for (i = 8; i < q->len; i++) v += ge[5]; for (i = lo; i < hi; i++) if (!q->t[i]) v += ge[6]; }
  return LU[u] < v; }
static u8 draw(const Play *q) { u8 a = P[(u8)nseed ^ q->sq], i; a = P[a ^ q->dir ^ (u8)(nseed >> 8)]; for (i = 0; i < q->len; i++) a = P[a ^ q->t[i]]; return a >> 1; }
/* a play or an exchange the search found. Returns what the next must beat */
s16 nerf_place(const Play *q) FAR { s16 v; if (q->dir == EXCHANGE) { v = q->eq + KS[nerf - 1][draw(q)] + (s16)((u8)((q->n << 3) - q->n) >> 3); if (!xany || q->eq > xeq) xeq = q->eq; if (!xany || v > xv) { xv = v; xbest = *q; } xany = 1; return -32000; }
  if (q->eq > maxeq || !any) { if (!any || q->eq > maxeq) { maxeq = q->eq; fall = *q; } any |= 1; }
  v = q->eq + PS[nerf - 1][draw(q)]; if ((v > bestv || (v == bestv && q->eq > top[0].eq)) && !missed(q)) { bestv = v; top[0] = *q; ntop = 1; }
  return bestv == -32000 ? -32000 : bestv - PS[nerf - 1][127] - 1; }      /* one less: equal draws go to the better play, whichever is found first */
/* the exchange, or if nothing was seen, the best play after all */
void nerf_finish(void) FAR { u8 i, vo, d = 0; s16 v, g; if (xany) { g = maxeq - xeq; if (g > 480) g = 480; vo = rk[1] + rk[5] + rk[9] + rk[15] + rk[21]; vo = vo > 3 ? vo - 3 : 3 - vo; for (i = 0; i < 27; i++) if (rk[i] > 1) d += rk[i] - 1;
    v = XC[nerf - 1][0] + (s16)((s32)g * XC[nerf - 1][1] / 256); for (; vo; vo--) v += XV; for (; d; d--) v += XD; if (rk[17] && !rk[21]) v += XQ; if (rk[0]) v += XB;
    if (LU[P[P[(u8)nseed ^ 85] ^ (u8)(nseed >> 8)]] < v || (!any && !ntop)) { top[0] = xbest; ntop = 1; return; } }
  if (!ntop && any) { top[0] = fall; ntop = 1; } }
