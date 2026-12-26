/* The leaves of the NES, those of the 5150: a table of 1 to 4 tiles only (31464 values); five and six tiles from sums over their parts of each size, weights by least
   squares (magpie-dos/pc5150/host/mkleaves.cpp, kind w4). Leaves of five or six leave one or two of the rack's tiles out, so each sum is the rack's, less what holds those. */
#ifdef DICT_CSW24
static const s16 w5[5] = {-21, -188, 214, -234, 248}, w6s[5] = {-230, -638, 569, -429, 235};
#else
static const s16 w5[5] = {-1, -140, 184, -218, 241}, w6s[5] = {-169, -368, 429, -369, 218};
#endif       /* 256ths; the constant in eighths */
#define K0(w) ((w) < -128 ? -1 : 0)     /* the constant, rounded */
static void leaves_c(u8 pool) {
  static u8 cnt[128]; static u16 ixs[64]; static s16 tot[5], q1[5][7], q2[5][7][7]; u8 i, j, n, m, h = 1, top_t = 0; s16 v; u16 ix;
  for (i = 0; i < 8; i++) bestleave[i] = -32000;
  for (j = 0; j < 5; j++) { tot[j] = 0; for (i = 0; i < 7; i++) { q1[j][i] = 0; for (n = 0; n < 7; n++) q2[j][i][n] = 0; } }
  cnt[0] = 0; lval[full] = 0;
  for (m = 1; m <= full && m; m++) { u8 at[4], k = 0; n = cnt[m] = (u8)(cnt[m >> 1] + (m & 1)); if (n > 4) { if (m == full) break; continue; } while (m >= (u8)(h + h) && h < 64) { h += h; top_t++; }
    j = m ^ h; ix = (u16)tri[n - 1][rtile[top_t]]; if (j) ix += ixs[j]; if (m < 64) ixs[m] = ix; v = LEAF(ix + (u16)loff[n]); lval[full ^ m] = v;
    tot[n] += v; for (i = 0; i < nrack; i++) if (m >> i & 1) at[k++] = i; for (i = 0; i < n; i++) { q1[n][at[i]] += v; for (j = 0; j < i; j++) q2[n][at[j]][at[i]] += v; } if (m == full) break; }
  for (m = full; m; m--) { n = cnt[m]; if (n == 5 || n == 6) { const s16 *w = n == 5 ? w5 : w6s; u8 a = 7, b = 7; s32 q = 0; for (i = 0; i < nrack; i++) if (!(m >> i & 1)) { if (a == 7) a = i; else b = i; }
      for (j = 1; j < 5; j++) { v = tot[j]; if (a < 7) v -= q1[j][a]; if (b < 7) v -= q1[j][b] - q2[j][a][b]; q += (s32)w[j] * v; } lval[full ^ m] = (s16)((q >> 8) + (n == 5 ? K0(w5[0]) : K0(w6s[0]))); } }
  if (nrack == 7) lval[0] = 0;
  if (pool) { static s16 f[128]; u8 at, t, s[4]; s32 q; for (m = 0; m < 127; m++) { n = cnt[m]; if (n > 5) continue;
      if (n == 5) { v = 0; for (i = 0; i < 7; i++) if (m >> i & 1) v += f[m ^ (1 << i)]; lval[127 ^ m] += (s16)(v * 13) >> 5; continue; }
      if (n == 4) { v = 0; for (i = 0; i < 7; i++) if (m >> i & 1) v += f[m ^ (1 << i)]; f[m] = v >> 2; lval[127 ^ m] += f[m] * 3; continue; }
      at = 0; for (i = 0; i < 7; i++) if (m >> i & 1) s[at++] = rtile[i];
      ix = (u16)loff[n + 1]; for (i = 0; i < n; i++) ix += (u16)tri[i + 1][s[i]]; at = 0; q = 0;
      for (t = 0; t < 27; t++) { while (at < n && s[at] < t) { ix -= (u16)tri[at + 1][s[at]]; ix += (u16)tri[at][s[at]]; at++; } if (poolw[t]) q += (s32)poolw[t] * LEAF(ix + (u16)tri[at][t]); }
      f[m] = (s16)(q >> 10); lval[127 ^ m] += (s16)(7 - n) * f[m]; } }
  for (m = 0; ; m++) { n = cnt[m]; if (n < 6 || (n == 6 && nrack == 7)) { v = lval[full ^ m]; if (v > bestleave[n]) bestleave[n] = v; } if (m == full) break; } }
