/* pack IN.PRG UNPACK.bin OUT.PRG: a TOS program made shorter, for a disk that is nearly full. UNPACK.bin is unpack.s, assembled, whose last 24 bytes are the table.
   The format: bit 0, a byte; 10, distance (its upper part from 1 as a gamma number, the lower 8 bits a byte) and length - 1; 11, the last distance again, and length.
   It looks for the shortest way (the last distance known only for the best way to each place), unpacks what it has made and compares */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char u8; typedef unsigned u32;
static u32 g4(const u8 *p) { return (u32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; } static void p4(u8 *p, u32 v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static u8 *get(const char *f, u32 *n) { FILE *p = fopen(f, "rb"); u8 *b = calloc(1, 1 << 22); if (!p) { perror(f); exit(1); } *n = fread(b, 1, 1 << 22, p); fclose(p); return b; }
static int bits(u32 v) { int n = 1; while (v > 1) { v >>= 1; n += 2; } return n; }
static u8 *o; static u32 on, bp; static int left; static void bit(int b) { if (!left) { bp = on; o[on++] = 0; left = 8; } o[bp] |= b << --left; }
static void gam(u32 v) { int k = 31; while (!(v >> k)) k--; while (k--) { bit(1); bit(v >> k & 1); } bit(0); }
static const u8 *in; static u32 ib; static int il; static int rb(void) { if (!il) { ib = *in++; il = 8; } return ib >> --il & 1; } static u32 rg(void) { u32 v = 1; while (rb()) v = 2 * v + rb(); return v; }
int main(int c, char **v) { u32 n, sn, t, d, b, img, u, i, j, k, all; u8 *f, *s, *a, *out, *chk; if (c != 4) { puts("pack IN.PRG UNPACK.bin OUT.PRG"); return 1; } f = get(v[1], &n); s = get(v[2], &sn);
  t = g4(f + 2); d = g4(f + 6); b = g4(f + 10); img = t + d; if (f[0] != 0x60 || f[1] != 0x1A || g4(f + 14) || (f[26] | f[27]) || img & 3 || b & 3) { puts("pack: not a program this can pack"); return 1; } a = f + 28; u = n - 28;
  { u32 *cost = malloc((u + 1) * 4), *len = calloc(u + 1, 4), *dis = calloc(u + 1, 4), *last = calloc(u + 1, 4), *prev = malloc(u * 4), *head = malloc(65536 * 4); memset(head, 255, 65536 * 4); for (i = 1; i <= u; i++) cost[i] = ~0u; cost[0] = 0;
    for (i = 0; i < u; i++) { u32 co = cost[i], q, best = 1; if (co + 9 < cost[i + 1]) { cost[i + 1] = co + 9; len[i + 1] = 1; dis[i + 1] = 0; last[i + 1] = last[i]; }
      if (last[i]) { q = last[i]; for (j = 0; i + j < u && a[i + j] == a[i + j - q]; j++) if (co + 2 + bits(j + 1) < cost[i + j + 1]) { cost[i + j + 1] = co + 2 + bits(j + 1); len[i + j + 1] = j + 1; dis[i + j + 1] = q; last[i + j + 1] = q; } }
      if (i + 1 < u) { u32 h = a[i] << 8 | a[i + 1]; for (q = head[h]; q != ~0u; q = prev[q]) { for (j = 2; i + j < u && a[i + j] == a[q + j]; j++) ; if (j > best) { u32 x = i - q, y = co + 2 + 8 + bits(((x - 1) >> 8) + 1); for (k = best + 1; k <= j; k++) if (y + bits(k - 1) < cost[i + k]) { cost[i + k] = y + bits(k - 1); len[i + k] = k; dis[i + k] = x; last[i + k] = x; } best = j; } } prev[i] = head[h]; head[h] = i; } }
    { u32 *w = malloc((u + 1) * 4), m = 0, was = 0, p = 0; for (i = u; i; i -= len[i]) w[m++] = i; o = calloc(1, 2 * u + 64); while (m--) { i = w[m]; if (!dis[i]) { bit(0); o[on++] = a[p]; } else { bit(1); if (dis[i] == was) { bit(1); gam(len[i]); } else { bit(0); was = dis[i]; gam(((was - 1) >> 8) + 1); o[on++] = was - 1; gam(len[i] - 1); } } p = i; } } }
  chk = malloc(u); in = o; for (i = j = 0; i < u; ) { if (!rb()) { chk[i++] = *in++; continue; } if (rb()) k = rg(); else { j = (rg() - 1) << 8; j += *in++ + 1; k = rg() + 1; } while (k--) { chk[i] = chk[i - j]; i++; } } if (i != u || memcmp(chk, a, u)) { puts("pack: it does not come out as it was"); return 1; }
  all = img + b; if (all < sn + on + 8 || all < u) { puts("pack: the program is too small for this"); return 1; } u32 pt = (sn + on + 3) & ~3; out = calloc(1, pt + 32); memcpy(out + 28, s, sn); memcpy(out + 28 + sn, o, on); { u8 *q = out + 28 + sn - 24; p4(q, pt); p4(q + 4, all); p4(q + 8, t); p4(q + 12, d); p4(q + 16, b); p4(q + 20, u); }
  memcpy(out, f, 28); p4(out + 2, pt); p4(out + 6, 0); p4(out + 10, all + 16); { FILE *p = fopen(v[3], "wb"); if (!p || fwrite(out, 1, pt + 32, p) != pt + 32 || fclose(p)) { perror(v[3]); return 1; } } printf("%s: %u bytes, packed %u\n", v[3], n, pt + 32); return 0; }
