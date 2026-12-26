/* The leaves of a full rack from the table of 1 to 4 tiles: what magpie-68k/engine/src/leaves4_c.h does, by way of magpie-dos/pc5150's sums (leaves86.h): a leave of five or six omits one or two tiles, so
   the sum of its parts of a size is the rack's, less those that hold them. lval, lcnt and the rest by the tiles LEFT or used as there. A rack of fewer tiles has leaves only with the bag empty, which need none */
#define TOT(n) ((s16 *)0xB500)[n]
#define Q1(n, i) ((s16 *)0xB510)[(u8)((n) << 3) | (i)]
#define Q2(n, i, j) ((s16 *)0xB600)[(u8)(((n) - 2) << 6 | (i) << 3) | (j)]     /* i < j */
#define ACCS ((s16 *)0xB400)
#define PLIST ((u8 *)0xB480)
extern const u8 *sumat; extern const u8 sumtab[]; void sumsz(s16 v); s16 poolz(void); u8 pn, pseg[4]; u16 pbase[4]; s16 pwt[28];
static u8 lcnt[128]; static u16 lix[64]; static s16 fsh[128];
static void leaves_c(u8 pool) { u8 i, j, n, m, h, top_t; s16 v; static s16 w[10]; if (!w[1]) for (i = 0; i < 10; i++) w[i] = LEAFW(i);
  memset((void *)0xB500, 0, 0x280); sumat = sumtab; h = 1; top_t = 0; lval[127] = 0;
  for (m = 1; m < 128; m++) { n = lcnt[m] = lcnt[m >> 1] + (m & 1); if (n > 4) continue; while (!(h & m) || (u8)(h + h) <= m && h < 64) { h += h; top_t++; }
    { u16 ix = (u16)tri[n - 1][rtile[top_t]]; j = m ^ h; if (j) ix += lix[j]; if (m < 64) lix[m] = ix; v = LEAF(ix + (u16)loff[n]); lval[127 ^ m] = v; sumsz(v); } }
  for (i = 0; i < 7; i++) for (j = i; j < 7; j++) { const s16 *k = i == j ? w + 5 : w; s32 q = *k++; for (n = 1; n < 5; n++) { v = TOT(n) - Q1(n, i); if (i != j) { v -= Q1(n, j); if (n > 1) v += Q2(n, i, j); } q += (s32)*k++ * v; } lval[(u8)(1 << i) | (u8)(1 << j)] = (s16)(q >> 8); }
  lval[0] = 0;
  if (pool) { u8 k = 0, *p = PLIST; for (i = 0; i < 27; i++) { v = poolw[i]; if (!v) continue; for (j = 0; j < k; j++) if (pwt[j] == v) break; if (j == k) pwt[k++] = v; *p++ = i << 1; *p++ = j << 1; } pwt[k] = 0; *p = 0xFF; memset(ACCS, 0, 56);
    for (m = 0; m < 127; m++) { n = lcnt[m]; if (n > 3) continue; { u8 s[3], at = 0, tw = 0; for (i = 0; i < 7; i++) if (m >> i & 1) { if (i && rtile[i] == rtile[i - 1] && !(m >> (i - 1) & 1)) tw = i; s[at++] = rtile[i]; } if (tw) v = fsh[(m ^ (u8)(1 << tw)) | (u8)(1 << (tw - 1))];
        else { u16 b = (u16)loff[n + 1] + 10; for (i = 0; i < n; i++) { b += (u16)tri[i + 1][s[i]]; pseg[i] = (s[i] << 1) + 1; } pseg[n] = 0xFF; pbase[0] = b + b; for (i = 0; i < n; i++) { b += (u16)tri[i][s[i]] - (u16)tri[i + 1][s[i]]; pbase[i + 1] = b + b; } pn = n; v = poolz(); } }
      fsh[m] = v; lval[127 ^ m] += (s16)(7 - n) * v; }
    for (n = 4; n < 6; n++) for (m = 1; m < 127; m++) if (lcnt[m] == n) { v = 0; for (i = 0, h = 1; i < 7; i++, h += h) if (m & h) v += fsh[m ^ h]; if (n == 4) { v >>= 2; fsh[m] = v; lval[127 ^ m] += v + v + v; } else lval[127 ^ m] += (s16)(v * 13) >> 5; } }
  for (i = 0; i < 8; i++) bestleave[i] = -32000; { const s16 *l = lval + 127; const u8 *q = lcnt; for (i = 127; i; i--) { v = *l--; n = *q++; if (v > bestleave[n]) bestleave[n] = v; } } }
