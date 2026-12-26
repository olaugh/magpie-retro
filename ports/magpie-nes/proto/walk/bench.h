/* the 6502 walk beside the C one: every start of every turn, the same threshold after it */
#include <stdint.h>
typedef struct NES NES; NES *nes_new(const u8 *, int); int64_t nes_cycles(NES *); void nes_bench(NES *, int pc); u8 *nes_ram(NES *), *nes_wram(NES *);
static NES *bn; static s16 bbef; double bimp, bcyc, bentry; static double Bst[2][12]; int bbad, bstarts;
static u8 *slurp(const char *n, long *z) { FILE *f = fopen(n, "rb"); static u8 b[1 << 20]; *z = fread(b, 1, 1 << 20, f); fclose(f); return b; }
static void bench_init(void) { static u8 im[16 + (1 << 20) + 8192]; long z; u8 *b = slurp(getenv("NW"), &z); int i; memcpy(im, "NES\x1a", 4); im[4] = 64; im[5] = 1; im[6] = 0x50; memcpy(im + 16, b, z); b = slurp(getenv("KBIN"), &z); memcpy(im + 16 + 127 * 8192, b, z); b = im + 16 + 127 * 8192;
  for (i = 0; i < 256; i++) { b[0x1C00 + i] = i >> 5; b[0x1D00 + i] = (i & 24) | 128; b[0x1E00 + i] = (((i >> 3 & 3) + 1) % 3) * 8 | 128; } bn = nes_new(im, sizeof im); }
#define R nes_ram(bn)
static void put(int a, int v) { R[a] = v; R[a + 1] = v >> 8; }
static u16 bn_n; static u8 *bw;
static void bench_line(u8 c0) { u8 i, k, t; u8 *r = R, bm = 0; if (!bn) bench_init(); r = R; for (i = 0; i < nrack; i++) if (!rtile[i]) bm |= 1 << i; r[0x0D] = bm; r[0x0E] = full & ~bm; r[0x0B] = conn; r[0x0C] = c0; put(8, thresh); bbef = thresh; r[0x1D] = 0;
  { static const u8 lp[16] = {0xBE, 0, 0x80, 0xBD, 0, 3, 0x29, 0, 0xD0, 3, 0xC8, 0xD0, 0xF3, 0x4C}; memcpy(r + 0x40, lp, 14); put(0x4E, KHIT); }
  for (int a = 0; a < 256; a++) { u8 l = a & 31, m = rmask & bit[l] ? bm : 0; for (i = 0; i < nrack; i++) if (l && rtile[i] == l) m |= 1 << i; r[0x300 + a] = m | (a & 128); }
  for (int a = 0; a < 128; a++) { u8 av = a & full, us = full ^ av, n = 0; s16 f; for (i = 0; i < nrack; i++) n += us >> i & 1; f = leave_value(us, n) + (n == 7 ? 400 : 0); r[0x400 + a] = f; r[0x480 + a] = f >> 8; for (i = 0; i < 7; i++) if (a >> i & 1) break; r[0x500 + a] = 1 << i; r[0x580 + a] = !n ? 1 : n == 1 && D ? 2 : 0; }
  for (i = 0; i < 32; i++) for (k = 0; k < 4; k++) r[0x600 + k * 32 + i] = i < 27 ? points[i] * k : 0; for (i = 0; i < 32; i++) r[0x680 + i] = 1 << (i & 7), r[0x6A0 + i] = (i >> 3) * 16;
  for (i = 0; i < 16; i++) { u8 q = line | i, tl = i < 15 ? L[q] : 0; u32 s = i < 15 ? S[q] & rmask : 0; u8 mm = 0; for (k = 0; k < nrack; k++) if (rtile[k] ? (s & bit[rtile[k]]) != 0 : s != 0) mm |= 1 << k; for (k = 0; k < 4; k++) r[0x6C0 + k * 16 + i] = s >> (8 * k);
    r[0x700 + i] = tl & 31; r[0x710 + i] = mm; t = i < 15 ? bon[q] : 0; r[0x720 + i] = t == 1 ? 64 : t == 2 ? 96 : 32; r[0x730 + i] = t >= 3 ? t - 1 : 0; r[0x740 + i] = X[q] != NOCROSS; r[0x750 + i] = X[q]; r[0x760 + i] = i < 14 ? L[q + 1] != 0 : 0; r[0x770 + i] = tl & BLANK ? 0 : points[tl]; r[0x140 + i] = endb[i]; r[0x150 + i] = endb[i] >> 8; }
  r[0x0A] = lim; bn_n = 0; bw = nes_wram(bn); }
static void bench_run(void) { int64_t t; if (!bn_n || R[0x1D]) { bn_n = 0; return; } put(0x16, 0x6000); put(0x18, bn_n); t = nes_cycles(bn); nes_bench(bn, 0xE000); bcyc += nes_cycles(bn) - t; bn_n = 0; }
static void bench_entry(const Pre *q, u8 j) { if (bn_n == 500) bench_run(); u8 *w = bw + 16 * bn_n++, i, m = 0, wm = 1; u32 a = q->node, k; const Pre *z = q; u8 st[8];  for (i = j; i--; z = &pre[z->from]) st[i] = z->t; for (i = 0; i < j; i++) { u8 b = bon[line | (first + i)], v = st[i] & BLANK ? 0 : points[st[i]]; m += b == 1 ? 2 * v : b == 2 ? 3 * v : v; if (b == 3) wm *= 2; if (b == 4) wm *= 3; }
  w[0] = a; w[1] = a >> 8 & 31; w[2] = (a >> 16) * 8 + (a >> 13 & 7) | 128; w[3] = full ^ q->mask; w[4] = first + j; w[5] = m; w[6] = w[7] = 0; w[8] = wm * 8; }
static void bench_go(s16 after) { u8 *r = R; bench_run(); bstarts++; if (after > bbef) bimp = bcyc; { s16 x = r[8] | r[9] << 8; if (x != after && bbad++ < 5) printf("start dir %d line %02x sq %d: 6502 %d, C %d, before.. lim %d rack %d blanks %d\n", D, line, first, x, after, r[0x0A], nrack, rk[0]); } }
