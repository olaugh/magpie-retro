#include <string.h>
/* the C side of gengb.s. Pages at fixed places, known to both */
#define PCN ((u8 *)0xC100)      /* tiles left by letter; +$20 its first bit's number in the rack; +$40 1, 2, 4 .. */
#define PSQ ((u8 *)0xC200)      /* the line, 16 bytes each: see gengb.s */
#define PPT ((u8 *)0xC300)      /* eighths by letter, plain, double, triple */
#define PFIN ((u8 *)0xC400)     /* value of what is left by tiles used: low bytes, then high from +$80 */
extern u8 g_few, g_c, g_left, g_a, g_from, g_to, g_used, g_nleft, g_wm, g_first; extern s16 g_ms, g_cs, g_thresh, g_eq;       /* gengb.s */
void gen_left(addr a) NONBANKED; void gen_right(addr a) NONBANKED;
static void prepare_gb(void) { u8 i, p; prepare(); memset(PCN, 0, 256); for (i = 0; i < 27; i++) { PCN[i] = rk[i]; PCN[i + 32] = lbase[i]; p = SUBBED(i) ? 0 : points[i]; PPT[i] = p << 3; PPT[i + 32] = p << 4; PPT[i + 64] = (p << 3) + (p << 4); PPT[i + 0x60] = (allowed & bit[i]) != 0; } g_few = allowed != ALL_LETTERS; for (i = 0; i < 8; i++) PCN[i + 64] = 1 << i; for (i = 0; ; i++) { PFIN[i] = (u8)fin[i]; PFIN[i | 0x80] = (u8)((u16)fin[i] >> 8); if (i == full) break; } g_nleft = nrack; }
static void layout(u8 left) { u8 i, k, b, x, *s = PSQ; const u8 *m; s16 v; for (i = 0; i < 16; i++, s++) { k = line | i; b = bon[k]; x = L[k]; s[0] = x; s[0xA0] = 0; if (x) { v = x & BLANK ? 0 : points[x]; v <<= 3; s[0xB0] = (u8)v; continue; }
    { u32 z = S[k]; if (left && i == A) z &= anchorset; m = (const u8 *)&z; s[0x10] = m[0]; s[0x20] = m[1]; s[0x30] = m[2]; s[0x40] = m[3]; s[0x50] = z == ALL_LETTERS; } x = X[k]; if (x == NOCROSS) v = -1; else { v = x; v <<= 3; } s[0x60] = (u8)v; s[0x70] = (u8)((u16)v >> 8); s[0x80] = b >= 3 ? b - 2 : 0; s[0xC0] = b >= 3 || x != NOCROSS; s[0x90] = b == 1 ? 32 : b == 2 ? 64 : 0; }
  g_thresh = thresh; g_a = A; g_c = A; g_left = LEFT; g_ms = g_cs = 0; g_wm = 1; g_used = 0; }
void record_gb(void) BANKED { static Play q; s16 e = g_eq; u8 n, i, k = 0, *s = PSQ + g_from; plays_seen++; n = g_to - g_from + 1; for (i = 0; i < n; i++, s++) if (!s[0]) { k++; q.t[i] = s[0xA0]; } else q.t[i] = 0;
  if (k == 1 && D && X[line | A] != NOCROSS) return; for (i = n; i < 16; i++) q.t[i] = 0; i = g_from; q.score = (e - fin[g_used]) >> 3; if (k == 7) q.score += 50; if (!onboard) { e += opening(q.t, i, n); if (e <= thresh) return; }
  q.eq = e; q.sq = D ? SWAP((u8)(line | i)) : (u8)(line | i); q.dir = D; q.len = n; q.n = k; place(&q); g_thresh = thresh; }
extern u8 sh_at, sh_left, sh_keep; extern u16 sh_best; void shadow_run(void) NONBANKED;    /* shadow_c, in shadowgb.s */
static s16 shadow_gb(u8 a, u8 l) { sh_at = 0x80 | (a << 3); sh_left = 0x80 | (l << 3); sh_keep = 0x70 | (nrack << 1); shadow_run(); return (s16)(sh_best ^ 0x8000); }
#define SHADOW(a, l) shadow_gb(a, l)
#define SHADOWPREP memcpy(PCN + 0x60, dsum, 9)
#define PREPARE prepare_gb()
#define RIGHT(a, c, ms) { layout(0); g_first = c; g_ms = (ms) << 3; gen_right(a); }
#define LEFTGEN { layout(1); gen_left(ROOT); }
