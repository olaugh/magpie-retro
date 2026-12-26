/* The leaves of the 5150: a table of 1 to 4 tiles only (31464 values); five and six tiles from sums over their parts of each size, weights by least
   squares (host/mkleaves.cpp, kind w4). Leaves of five or six leave one or two of the rack's tiles out, so each sum is the rack's, less what holds those. */
#ifdef DICT_BOTH                /* the game: chosen when the words are loaded. 0 NWL23, 1 CSW24 */
extern u8 dict; static const s16 w5x[2][5] = {{-1, -140, 184, -218, 241}, {-21, -188, 214, -234, 248}}, w6x[2][5] = {{-169, -368, 429, -369, 218}, {-230, -638, 569, -429, 235}};
#define w5 w5x[dict]
#define w6s w6x[dict]
#elif defined(DICT_CSW24)
static const s16 w5[5] = {-21, -188, 214, -234, 248}, w6s[5] = {-230, -638, 569, -429, 235};
#else
static const s16 w5[5] = {-1, -140, 184, -218, 241}, w6s[5] = {-169, -368, 429, -369, 218};
#endif       /* 256ths; the constant in eighths */
#define K0(w) ((w) < -128 ? -1 : 0)     /* the constant, rounded */
#ifdef ASM86
/* the same for a full rack, most of it in leaves86.asm. lprog: for each set of up to four tiles, where its number comes from, where its value and the
   sums it is part of are; made once */
u16 lprog[98 * 6 + 729], trw[5][27], loffw[6], poolat[27], pooln; extern u16 poolacc[28]; s16 poolwt[27]; static u16 lix[128], ladd[5][7]; s16 tot[5], q1[5][7], q2[5][7][7]; u8 lcnt[128];
void __cdecl __far leavesum(void); void __cdecl __far leave56(const s16 *five, const s16 *six, s16 k5, s16 k6); void __cdecl __far pool86(void);
static void lprogram(void) { u16 *p = lprog; u8 m, n, h, top_t, i, j, at[4], k; for (i = 0; i < 5; i++) for (j = 0; j < 27; j++) trw[i][j] = (u16)tri[i][j]; for (i = 0; i < 6; i++) loffw[i] = (u16)loff[i];
  for (m = 1; m < 128; m++) { n = lcnt[m] = (u8)(lcnt[m >> 1] + (m & 1)); if (n > 4) continue; for (h = 64, top_t = 6; !(m & h); h >>= 1) top_t--;
    *p++ = (u16)&lix[m ^ h]; *p++ = (u16)&ladd[n - 1][top_t]; *p++ = (u16)&lix[m]; *p++ = (u16)loff[n]; *p++ = (u16)&lval[127 ^ m]; *p++ = 1 + n + n * (n - 1) / 2;
    *p++ = (u16)&tot[n]; for (k = i = 0; i < 7; i++) if (m >> i & 1) at[k++] = i; for (i = 0; i < n; i++) { *p++ = (u16)&q1[n][at[i]]; for (j = 0; j < i; j++) *p++ = (u16)&q2[n][at[j]][at[i]]; } } *p = 0; }
static void leaves7(u8 pool) { u8 i, j, n; s16 v; if (!lcnt[1]) lprogram();
  memset(tot, 0, sizeof tot); memset(q1, 0, sizeof q1); memset(q2, 0, sizeof q2); for (j = 0; j < 4; j++) for (i = 0; i < 7; i++) ladd[j][i] = trw[j][rtile[i]];
  leavesum(); leave56(w5 + 1, w6s + 1, K0(w5[0]), K0(w6s[0])); lval[0] = lval[127] = 0;
  if (pool) { /* tiles of the same weight together; those of none to a place nobody reads */
    pooln = 0; for (i = 0; i < 27; i++) { v = poolw[i]; if (!v) { poolat[i] = (u16)&poolacc[27]; continue; } for (j = 0; j < pooln; j++) if (poolwt[j] == v) break; if (j == pooln) poolwt[pooln++] = v; poolat[i] = (u16)&poolacc[j]; } pool86(); }
  for (i = 0; i < 8; i++) bestleave[i] = -32000; { const s16 *l = lval + 127; const u8 *q = lcnt; for (i = 127; i; i--) { v = *l--; n = *q++; if (v > bestleave[n]) bestleave[n] = v; } } }
#endif
static void leaves_c(u8 pool) {
#ifdef ASM86
  if (nrack == 7) { leaves7(pool); return; } {
#endif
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
#ifdef ASM86
}
#endif
