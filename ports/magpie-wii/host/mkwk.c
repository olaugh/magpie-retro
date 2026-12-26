/* mkwk WORDS.txt OLD.WK OUT.WK (built once with -DDICT_CSW24): how well known each word is, for the rated players, in 60-70% of the room: the old file is a table of 2^18 or 2^19 half bytes, of which the exclusive or of three
   gives the grade. This one has 1.23 half bytes a word, in three thirds; the words' hashes are the old ones, so what a player knows stays the same. See engine/wk.h */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char u8; typedef signed char s8; typedef unsigned short u16; typedef short s16; typedef unsigned u32; typedef int s32;
#ifdef DICT_CSW24
#include "../common/build/nerf_CSW24.h"
#else
#include "../common/build/nerf_NWL23.h"
#endif
#include "../engine/wk.h"
static u8 old[1 << 18];
static void hash(const u8 *w, int n, u8 *h) { int j, i; u8 a = 0, x; for (j = 0; j < 7; j++) { x = a; for (i = n - 1; i >= 0; i--) x = P[x ^ w[n - 1 - i]]; h[j] = x; a += 37; } }
int main(int c, char **v) { FILE *f = fopen(v[1], "r"); char b[64]; static u32 e[300000][3]; static u8 g[300000]; u32 n = 0, i, j, S, *deg, *xr, *st, *ord, *at, no = 0, ns = 0; u8 *t; FILE *o = fopen(v[2], "rb"); fread(old, 1, sizeof old, o); fclose(o);
  while (fscanf(f, "%63s", b) == 1) { u8 w[16], h[7], r = 0; int l = strlen(b); u32 x, k; if (l > 15 || l < 2) continue; for (i = 0; i < l; i++) w[i] = b[i] & 31; hash(w, l, h); x = h[6]; for (j = 0; j < 6; j += 2) { k = (x & WKM) << 16; k |= h[j] | h[j + 1] << 8; i = old[k >> 1]; if (h[j] & 1) i >>= 4; r ^= i; x >>= 2; } g[n] = r & 15; e[n][0] = h[0] | h[1] << 8 | (h[6] & 7) << 16; e[n][1] = h[2] | h[3] << 8 | (h[6] >> 2 & 7) << 16; e[n][2] = h[4] | h[5] << 8 | (h[6] >> 4 & 7) << 16; n++; } fclose(f);
  for (S = (u32)(n * 1.23 / 3) + 16;; S += S / 200) { u32 Z = S * 3; no = ns = 0; deg = calloc(Z, 4); xr = calloc(Z, 4); st = calloc(Z * 2, 4); ord = calloc(n, 4); at = calloc(n, 4); for (i = 0; i < n; i++) for (j = 0; j < 3; j++) { u32 a = WK_CELL(e[i][j], j, S); deg[a]++; xr[a] ^= i; }
    for (i = 0; i < Z; i++) if (deg[i] == 1) st[ns++] = i; while (ns) { u32 a = st[--ns]; if (deg[a] != 1) continue; i = xr[a]; ord[no] = i; at[no++] = a; for (j = 0; j < 3; j++) { u32 q = WK_CELL(e[i][j], j, S); deg[q]--; xr[q] ^= i; if (deg[q] == 1) st[ns++] = q; } }
    if (no == n) break; if (S > n) { puts("no table"); return 1; } }
  t = calloc(S * 3 + 2, 1); for (i = n; i--; ) { u8 z = g[ord[i]]; for (j = 0; j < 3; j++) { u32 q = WK_CELL(e[ord[i]][j], j, S); if (q != at[i]) z ^= t[q]; } t[at[i]] = z; }
  for (i = 0; i < n; i++) { u8 z = 0; for (j = 0; j < 3; j++) z ^= t[WK_CELL(e[i][j], j, S)]; if (z != g[i]) { puts("WRONG"); return 1; } }
  f = fopen(v[3], "wb"); fwrite(&S, 4, 1, f); for (i = 0; i < S * 3; i += 2) fputc(t[i] | t[i + 1] << 4, f); fclose(f); printf("%u words, %u bytes, every grade checks\n", n, 4 + (S * 3 + 1) / 2); return 0; }
