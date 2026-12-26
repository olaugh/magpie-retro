/* The resident part's data: the game and whatever else must outlive a search */
#include "mg.h"
const u8 points[27] = {0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10};
const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1};
/* 0, 1 DL, 2 TL, 3 DW, 4 TW */
#define ROW(a, b, c, d, e, f, g, h) a, b, c, d, e, f, g, h, g, f, e, d, c, b, a, 0
#define R0 ROW(4,0,0,1,0,0,0,4)
#define R1 ROW(0,3,0,0,0,2,0,0)
#define R2 ROW(0,0,3,0,0,0,1,0)
#define R3 ROW(1,0,0,3,0,0,0,1)
#define R4 ROW(0,0,0,0,3,0,0,0)
#define R5 ROW(0,2,0,0,0,2,0,0)
#define R6 ROW(0,0,1,0,0,0,1,0)
#define R7 ROW(4,0,0,1,0,0,0,3)
const u8 bon[256] = {R0, R1, R2, R3, R4, R5, R6, R7, R6, R5, R4, R3, R2, R1, R0};
u8 let[256], crs[4][480], onboard, rk[27], orack[27], inbag; Play top[NTOP]; u8 ntop, want, nerf, blim, cutkeys; u16 nseed, limit, began; Hit hits[NTOP]; u8 nh;
Game G; u16 seed; Turn tl[MAXTURNS]; Sim sim; Play arm[NTOP + 1]; Slot slots[SLOTS];
Play pv; u8 arg, badword[16], bdat, crsok, showing; Think think_; s16 lostby; u8 ownat;
/* ---- plays packed: 15 bytes for 24 ---- */
void pack(const Play *p, u8 *q) { u8 i, k = 0, t; u16 m = 0, b = 1; Turn *h = (Turn *)q; h->sq = p->sq; h->dl = p->dir << 6 | p->len; for (i = 0; i < 7; i++) h->t[i] = 255; for (i = 0; i < p->len; i++, b <<= 1) if (p->dir == EXCHANGE || p->t[i]) { t = p->t[i]; m |= b; h->t[k++] = t; } h->m = m; h->score = p->score; h->eq = p->eq; }
void unpack(const u8 *q, Play *p) { u8 i, k = 0; u16 m; const Turn *h = (const Turn *)q; p->sq = h->sq; p->dir = h->dl >> 6; p->len = h->dl & 63; m = h->m; for (i = 0; i < 16; i++, m >>= 1) p->t[i] = m & 1 ? h->t[k++] : 0; p->n = k; p->score = h->score; p->eq = h->eq; }
u16 rnd(u16 n) { u16 m = 1, r; while (m < n) m <<= 1; do { seed ^= (u16)(seed << 7); seed ^= seed >> 9; seed ^= (u16)(seed << 8); r = seed & (m - 1); } while (r >= n); return r; }
void draw_up(u8 p) { u8 c = 0, i; u8 *r = G.rack[p]; for (i = 0; i < 27; i++) c += r[i]; while (c < 7 && G.nbag) { r[G.bag[--G.nbag]]++; c++; } }
/* ---- a tile on the small board ---- */
#define FONT5
#include "font.h"
u8 bupper;
void vsq(u8 sq, u8 t, u8 c) { u8 x = sq & 15, y = sq >> 4, k, b, f, i, w; const u8 *g; u8 *p = &ABS(u8, SCREEN + (u16)(BY + y * 6) * 80 + BX / 2 + x * 3); f = C_INK; i = t & 31; if (t & BLANK) { f = C_BLANK; if (!bupper) i += 32; } g = font5[i + 32]; w = g[6] == 5 ? 0 : 1;
  c = c ? C_PEND : C_SIM; b = c << 4 | c; for (k = 0; k < 6; k++, p += 80) { u8 r = g[k] >> w, m; for (m = 0; m < 3; m++, r <<= 2) p[m] = (r & 0x80 ? f << 4 : b & 0xF0) | (r & 0x40 ? f : c); } }
#ifdef HOST
volatile u8 stopf, taps, held; volatile u16 ticks;
#endif
