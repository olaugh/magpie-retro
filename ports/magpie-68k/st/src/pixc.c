/* The loops of pix68.s in C, for tests on a host and to read */
#include "draw.h"
#include "pix.h"
static u32 g16(const u8 *p) { return (u32)p[0] << 8 | p[1]; } static void p16(u8 *p, u32 v) { p[0] = v >> 8; p[1] = v; }
static void put(u8 *p, u32 m, u32 v) { p16(p, (g16(p) & ~m) | (v & m)); }
#define ROWS u16 i, r = j->row >> 1; u8 *d = j->d; for (i = 0; i < j->h; i++, d += j->line, r = (r + 4) & 15)
void k_mask(const FillJob *j) { ROWS put(d, j->m & 0xFFFF, j->pat[r]); }
void k_maskl(const FillJob *j) { ROWS { put(d, j->m >> 16, j->pat[r]); put(d + 2, j->m & 0xFFFF, j->pat[r]); } }
void k_mask2(const FillJob *j) { u8 q; ROWS for (q = 0; q < 2; q++) put(d + 2 * q, j->m & 0xFFFF, j->pat[r + q]); }
void k_mask4(const FillJob *j) { u8 q; ROWS for (q = 0; q < 4; q++) put(d + 2 * q, j->m & 0xFFFF, j->pat[r + q]); }
void k_run1(const FillJob *j) { u16 k; ROWS for (k = 0; k < j->n; k++) p16(d + 2 * k, j->pat[r]); }
void k_run2(const FillJob *j) { u16 k; ROWS for (k = 0; k < 2 * j->n; k++) p16(d + 2 * k, j->pat[r + (k & 3)]); }
/* mode 0 set, 1 clear, 2 pattern, 3 two planes, 4 two planes and a pattern, 5 four planes */
static void any(const GlyJob *j, u8 v, u8 mode) { const u8 *s = j->s; u8 k, q, n = v == V_BN || v == V_WN ? 1 : 2, np = mode < 3 ? 1 : mode < 5 ? 2 : 4; ROWS { u32 m = v <= V_BW ? s[0] : g16(s); s += v <= V_BW ? 1 : j->stride;
    switch (v) { case V_BN: m = (m << j->sh | m >> (16 - j->sh)) & 0xFFFF; m <<= 16; break; case V_BW: m = m << 16 >> j->sh; break; case V_WN: m = m >> j->sh << 16; break; case V_WR: m = m << 16 >> j->sh; break; default: m <<= j->sh; }
    for (k = 0; k < n; k++, m <<= 16) for (q = 0; q < np; q++) put(d + 2 * (k * np + q), m >> 16, mode == 0 ? 0xFFFF : mode == 1 ? 0 : j->pat[(mode == 2 || mode == 4 ? r : 0) + q]); } }
#define K(n, m) static void n##0(const GlyJob *j) { any(j, 0, m); } static void n##1(const GlyJob *j) { any(j, 1, m); } static void n##2(const GlyJob *j) { any(j, 2, m); } static void n##3(const GlyJob *j) { any(j, 3, m); } static void n##4(const GlyJob *j) { any(j, 4, m); } Kern *const k_##n[5] = {n##0, n##1, n##2, n##3, n##4};
K(set, 0) K(clr, 1) K(p1, 2) K(i2, 3) K(p2, 4) K(i4, 5)
