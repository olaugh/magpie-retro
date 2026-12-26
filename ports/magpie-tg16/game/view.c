/* The picture, 320 x 224: two layouts, the game's with squares of 14 x 13 and a panel of 96, the review's with squares of 11 and one of 136. Everything drawn is remembered (a byte a square, a sum a row of the panel),
   and only what differs is drawn again. All of it between searches: a search has the video RAM's pointers. Nothing is ever cut: what does not fit is set closer, then goes on in a second line; cuts counts what failed all the same */
#include "app.h"
#include "sim.h"
#ifdef HOST
#include "hostvid.h"
#else
extern u8 rowlo[28], rowhi[28];
void vdc_reg(u8 r, u16 v), vce_set(u8 v), vce_col(u16 n, u16 grb), g_fillr(void), g_bitsr(void);
#define g_ax (*(volatile u16 *)0x2050)
#define g_ay (*(volatile u8 *)0x2052)
#define g_aw (*(volatile u16 *)0x2053)
#define g_ah (*(volatile u8 *)0x2055)
#define g_ac (*(volatile u8 *)0x2056)
#define g_ap (*(const u8 *volatile *)0x2057)
static __attribute__((noinline)) void g_fill(u16 x, u8 y, u16 w, u8 h, u8 c) { g_ax = x; g_ay = y; g_aw = w; g_ah = h; g_ac = c; g_fillr(); }
static __attribute__((noinline)) void g_bits(u16 x, u8 y, const u8 *p, u8 h, u8 c) { g_ax = x; g_ay = y; g_ap = p; g_ah = h; g_ac = c; g_bitsr(); }
#endif
/* palette 0, left of the panel; palette 2 is the message's: the same, but 14 may glow and 13 is a bright red; 3 to 10 the running clock's; 1 the panel's */
enum { C_PAGE, C_EMPTY, C_GRID, C_TW, C_DW, C_TL, C_DL, C_LAB, C_FACE, C_INK, C_LAST, C_PEND, C_RED, C_COORD, C_GOOD, C_CUR };
enum { P_PAGE, P_TEXT, P_QUIET, P_LINE, P_SEL, P_GOOD, P_AMBER, P_ORANGE, P_BAD, P_ME, P_IT };
extern const u8 pta[], txn[], txnw[], tla[], tlb[], tlc[], tls[], laba[], labb[], txa[], txaw[], txb[], txbw[], rk13[], ckf[], ckp[];
extern u16 pulse[4];
u8 cuts; static u8 study;
#define PX0 4
#define MSGX (study ? 14 : 138)
#define MSGY (study ? 189 : 207)
#define MSGW (study ? 166 : 84)
#define RACKX 14
#define RACKY 207
#define HINTY 205
static u16 panx; static u8 across, bx, by, sw, sh;        /* the panel's first column and how wide its text may be; the first square and the squares' size, the line included */
#define RGB(r, g, b) ((g) << 6 | (r) << 3 | (b))
static const u16 pals[2][2][16] = {
 {{RGB(0,0,1), RGB(1,2,2), RGB(0,0,1), RGB(5,1,1), RGB(5,3,4), RGB(1,3,6), RGB(2,4,6), RGB(6,6,6), RGB(7,6,4), RGB(1,0,1), RGB(7,7,2), RGB(5,6,7), RGB(6,0,1), RGB(4,5,5), RGB(3,7,3), RGB(7,7,7)},
  {RGB(0,0,1), RGB(7,7,7), RGB(4,5,5), RGB(2,2,3), RGB(1,2,3), RGB(3,7,3), RGB(7,6,2), RGB(7,4,1), RGB(7,2,2), RGB(3,5,7), RGB(6,3,6)}},
 {{RGB(7,7,6), RGB(6,6,5), RGB(4,4,4), RGB(6,2,2), RGB(7,4,5), RGB(2,4,7), RGB(4,6,7), RGB(1,1,1), RGB(7,5,2), RGB(1,0,0), RGB(7,7,1), RGB(5,7,5), RGB(5,0,0), RGB(3,3,2), RGB(0,3,0), RGB(0,0,2)},
  {RGB(7,7,6), RGB(0,0,1), RGB(3,3,3), RGB(5,5,4), RGB(6,6,4), RGB(0,3,0), RGB(5,2,0), RGB(6,2,0), RGB(6,0,0), RGB(1,2,6), RGB(5,1,4)}}};
static const u16 glow[2][4] = {{RGB(3,7,3), RGB(2,5,2), RGB(1,3,2), RGB(2,5,2)}, {RGB(0,3,0), RGB(1,4,1), RGB(3,5,3), RGB(1,4,1)}};
void v_theme(void) { u8 p, i, l = opt.light; for (p = 0; p < 2; p++) for (i = 0; i < 16; i++) vce_col(p << 4 | i, pals[l][p][i]); vce_col(256, pals[l][0][0]);      /* the border's color is number 256 */
  for (i = 0; i < 16; i++) vce_col(32 | i, i == 13 ? pals[l][1][P_BAD] : pals[l][0][i]); for (i = 0; i < 4; i++) pulse[i] = glow[l][i];
  for (p = 3; p < 11; p++) { vce_col(p << 4 | 13, pals[l][1][P_TEXT]); vce_col(p << 4 | 15, pals[l][1][P_SEL]); } ckcol[0] = pals[l][1][P_TEXT]; ckcol[1] = pals[l][1][P_SEL]; ckcol[2] = pals[l][1][P_BAD]; ckdirty = 15; }
#define TILE0 128
static void cell(u8 x, u8 y, u8 pal) { vdc_reg(0, (u16)y << 6 | x); vdc_reg(2, (TILE0 + (u16)y * 40 + x) | (u16)pal << 12); }

/* ---- the board ---- */
static u8 shadow[240], rshadow[7], ends[2];     /* what a square shows: letter | blank << 5 | kind << 6; 31 as letter: nobody knows */
#define NONE 31
static const u8 value[27] = {0, 1, 3, 3, 2, 1, 4, 2, 4, 1, 8, 5, 1, 3, 1, 1, 3, 10, 1, 1, 1, 1, 4, 4, 8, 4, 10};
static void points_at(u16 x, u8 y, u8 v, u8 c) { if (v == 10) { g_fill(x - 2, y, 1, 5, c); v = 0; } g_bits(x, y, pta + 5 * v, 5, c); }
static void frame(u16 x, u8 y, u8 w, u8 h, u8 c) { g_fill(x, y, w, 1, c); g_fill(x, y + h - 1, w, 1, c); g_fill(x, y + 1, 1, h - 2, c); g_fill(x + w - 1, y + 1, 1, h - 2, c); }
static const u8 arrows[2][9] = {{0x00, 0x10, 0x18, 0xFC, 0xFE, 0xFC, 0x18, 0x10, 0x00}, {0x38, 0x38, 0x38, 0x38, 0xFE, 0x7C, 0x38, 0x10, 0x00}};
/* no word leaves its line, so a square before it or in another line comes out as 16 or more, or as past its end */
static u8 inplay(const Play *p, u8 i) { u8 d = p->dir, k; if (d > DOWN) return 0; k = i - p->sq; if (d) { if (k & 15) return 0; k >>= 4; } return k < p->len ? p->t[k] : 0; }
static u8 simn, simbase, simsq[24], simt[24];   /* the tiles of a sample on the board; simbase: those of the play it is about */
static u8 look(u8 i) { u8 t = let[0][i], k, d = Q_PLAIN; if (simn) { for (k = 0; k < simn; k++) if (simsq[k] == i) { t = simt[k]; d = Q_SIM; goto out; } } if (hl && (k = inplay(hl, i)) != 0) { t = k; d = Q_LAST; } else if (!t) for (k = 0; k < np; k++) if (psq[k] == i) { t = ptile[k]; d = Q_PEND; }
out: return (u8)((t & 31) | (t & BLANK) >> 2 | d << 6); }
static void draw_sq(u8 i, u8 v, u8 at_cur) { u8 c = i & 15, t = v & 31, blank = v & 32, kd = v >> 6, w = sw - 1, h = sh - 1, y = by + (i >> 4) * sh, f, k; u16 x = bx + c * sw;
  if (t) { f = kd == Q_SIM ? C_COORD : kd == Q_LAST ? C_LAST : kd == Q_PEND ? C_PEND : C_FACE; g_fill(x, y, w, h, f); f = kd == Q_SIM && opt.light ? blank ? C_DW : C_PAGE : blank ? C_RED : C_INK;        /* a simulation's tiles are dark in the light colors */
    if (blank && OUTLINE) { frame(x, y, w, h, f); if (study) g_bits(x + 3, y + 2, tls + 6 * t, 6, f); else { k = t == 17; g_bits(opt.nopoints ? x + 4 : x + 2, k ? y + 3 : y + 2, k ? tls + 6 * t : tlb + 9 * t, k ? 6 : 8, f); if (!opt.nopoints) points_at(x + 8, y + 5, 0, f); } }
    else if (study) { if (blank && opt.lower) g_bits(x + 3, y + 1, txa + ((u16)(t + 64) << 3), 8, f); else g_bits(x + 2, y + 1, tlb + 9 * t, 9, f); }
    else { u16 lx = opt.nopoints ? x + 3 : x + 1; if (blank && opt.lower) g_bits(lx, y + 1, tlc + 10 * t, 10, f); else g_bits(lx, y + 1, tla + 11 * t, 11, f); if (!opt.nopoints) points_at(x + 9, y + 6, blank ? 0 : value[t], f); }
    if (at_cur) { frame(x, y, w, h, C_TL); } return; }
  k = bon[i]; g_fill(x, y, w, h, k ? k == 4 ? C_TW : k == 3 ? C_DW : k == 2 ? C_TL : C_DL : C_EMPTY);
  if (at_cur) { frame(x, y, w, h, C_CUR); g_bits(x + ((w - 7) >> 1), y + ((h - 8) >> 1), arrows[down], 9, C_CUR); return; }
  if (k && !opt.nolabels) { const u8 *l = study ? labb : laba; u8 a = k & 1 ? 7 : 0, b = k > 2 ? 14 : 21, ly = study ? y + 2 : y + 3; g_bits(x + 1, ly, l + a, 7, C_LAB); g_bits(study ? x + 5 : x + 7, ly, l + b, 7, C_LAB); } }
static void sq(u8 i) { u8 v = look(i), a = i == cur && (focus == F_BOARD || focus == F_RACK); if (v == shadow[i] && !a) return; draw_sq(i, v, a); shadow[i] = a ? NONE : v; }
void v_board(void) { u8 i; for (i = 0; i < 240; i++) if ((i & 15) != 15) sq(i); }
/* the plays of a sample, as sim.c makes them: 0 the play looked at, which stays while it is tried again */
void simshow(u8 n, const Play *q) { static u8 was; u8 i, k, s = q->sq; if (opt.noshow || !simming) return;
  if (!n) { k = 0; if (simn && simbase && q->dir <= DOWN) { for (i = 0; i < q->len; i++, s += q->dir ? 16 : 1) if (q->t[i]) { if (k >= simbase || simsq[k] != s || simt[k] != q->t[i]) break; k++; } if (i == q->len && k == simbase) k = 255; } was = k == 255 ? simbase : 0; k = simn; simn = was; while (k > was) sq(simsq[--k]); if (was) return; simbase = 0; }
  s = q->sq; if (q->dir <= DOWN) for (i = 0; i < q->len; i++, s += q->dir ? 16 : 1) if (q->t[i] && simn < 24) { simsq[simn] = s; simt[simn++] = q->t[i]; sq(s); } if (!n) simbase = simn; }
void simshow_off(void) { u8 k = simn; simn = simbase = 0; while (k) sq(simsq[--k]); }
void v_rack(void) { u8 i, t, v, f; u16 x = RACKX; for (i = 0; i < 7; i++, x += 17) { u8 on = (focus == F_RACK || focus == F_SWAP) && i == sel, m = focus == F_SWAP && used[i]; t = slot[i]; if (used[i] && focus != F_SWAP) t = 255; v = (t == 255 ? 27 : t) | on << 5 | m << 6; if (v == rshadow[i]) continue; rshadow[i] = v;
    g_fill(x, RACKY - 2, 16, 2, on ? C_CUR : C_PAGE); if (t == 255) { g_fill(x, RACKY, 16, 16, C_EMPTY); continue; } f = m ? C_LAST : on ? C_PEND : C_FACE; g_fill(x, RACKY, 16, 16, f);
    if (t) g_bits(opt.nopoints ? x + 4 : x + 1, RACKY + 1, rk13 + 13 * t, 13, C_INK); else if (OUTLINE) frame(x, RACKY, 16, 16, C_RED); if (!opt.nopoints) points_at(x + 12 - (OUTLINE && !t), RACKY + 10 - (OUTLINE && !t), value[t], t ? C_INK : C_RED); } }

/* ---- text ---- */
/* s in the letters of a kind: 0 each as wide as the next, 1 set close. Returns how wide; with color 0 it only measures */
static u8 text(u16 x, u8 y, const char *s, u8 close, u8 c) { const u8 *f = close ? txb : txa, *w = close ? txbw : txaw; u8 n = 0, g; while (*s) { g = *s++ - 32; if (g && c) g_bits(x + n, y, f + ((u16)g << 3), 8, c); n += w[g]; } return n ? n - 1 : 0; }
/* figures and % + - . : and A to O, all as wide, strokes of two; the 1 of 10 to 15 in a coordinate is ; */
static u8 fig(u16 x, u8 y, const char *s, u8 c) { u8 n = 0, g; while (*s) { g = *s++ - 37; if (c) g_bits(x + n, y, txn + ((u16)g << 3), 7, c); n += txnw[g]; } return n ? n - 1 : 0; }
#define COORDW 22               /* the widest coordinate and a gap: words begin in one column */
static void coordinate(u16 x, u8 y, u8 c) { static char o[2]; const char *p = coor; if (*p == 'e') { text(x, y, p, 1, c); return; } for (; *p; p++) { o[0] = *p == '1' && p[1] >= '0' && p[1] <= '9' ? ';' : *p; x += fig(x, y, o, c) + 1; } }
/* word[], a play's: how 0 styled, as MAGPIEdx: tiles put down in heavy letters, those played through in light ones, a blank a red capital, no brackets; 1 as it is, 2 set close, 3 and 4 the same without the brackets */
static const u8 heavy[3][7] = {{0xC8, 0xE8, 0xE8, 0xD8, 0xD8, 0xC8, 0xC8}, {0x78, 0xC0, 0xC0, 0xD8, 0xC8, 0xC8, 0x78}, {0xD8, 0xD8, 0x70, 0x60, 0x60, 0x60, 0x60}};      /* N, G and Y made heavy by shifting read as M, 6 and run into the next */
static u8 wred = P_BAD;      /* a styled blank's color: the panel and the message have palettes of their own */
static u8 loose;            /* set close, and a pixel more on both sides of every bracket: V(A) ran together */
static u8 wd(u16 x, u8 y, u8 how, u8 c) { const char *s = word; u8 n = 0, ch, g, thr = 0, k, cc; static u8 b[8]; const u8 *f; u8 close = how == 2 || how == 4; for (; (ch = *s) != 0; s++) { cc = c; if (ch == '(' || ch == ')') { thr = ch == '('; if (how == 0 || how > 2) continue; }
    if (!how) { if (ch >= 'a') { ch -= 32; if (c) cc = wred; } g = ch - 32; f = txa + ((u16)g << 3); if (!thr) { if (c) { for (k = 0; k < 8; k++) b[k] = f[k] | f[k] >> 1; if (ch == 'N' || ch == 'G' || ch == 'Y') g_bits(x + n, y, heavy[ch == 'N' ? 0 : ch == 'G' ? 1 : 2], 7, cc); else g_bits(x + n, y, b, 8, cc); } n += 6; } else { if (c) g_bits(x + n, y, f, 8, cc); n += 5; } continue; }
    g = ch - 32; if (c) g_bits(x + n, y, (close ? txb : txa) + ((u16)g << 3), 8, c); n += close ? txbw[g] : txaw[g]; if (loose && how == 2 && (ch = s[1]) != 0 && (ch == '(' || ch == ')' || g == 8 || g == 9)) n++; } return n ? n - 1 : 0; }
/* where a play's name goes with a tail of figures: how it is set, and mode 0: all in one line; 1: the figures in a second; 2: the word in a second, from the edge on. Returns the lines */
static u8 pmode, phow, tight;       /* tight: there is no room for second lines, so styled words may get brackets instead */
static u8 plan(u8 room, u8 tail, u8 styled) { u8 h, h0 = !styled; loose = 0; if (styled && !tight) { h = wd(0, 0, 0, 0); phow = 0; pmode = h + COORDW + tail <= room ? 0 : h + COORDW <= room ? 1 : 2; if (h <= room) return pmode ? 2 : 1; } for (h = h0; h < 3; h++) if (wd(0, 0, h, 0) + COORDW + tail <= room) { pmode = 0; phow = h; if (h == 2) { loose = 1; if (wd(0, 0, 2, 0) + COORDW + tail > room) loose = 0; } return 1; }
  for (h = h0; h < 3; h++) if (wd(0, 0, h, 0) + COORDW <= room) { pmode = 1; phow = h; return 2; }
  for (h = h0; h < 5; h++) if (wd(0, 0, h, 0) <= room) { pmode = 2; phow = h; return 2; } cuts++; pmode = 2; phow = 4; return 2; }

/* ---- the panel: rows from the top down ---- */
#define NROWS 28
static struct { u8 y, h; u16 sum, all; } rc[NROWS]; static u8 rn, ry; static u16 hs, ha;    /* ha: the sum of all that hs has been: one sum alone took 143 for 163, and without its turn by a bit the two took 443 with a clock for 461 without */
static void h8(u8 v) { hs = (u16)((hs << 5 | hs >> 11) ^ v) + 0x9E37u; ha = (u16)(ha << 1 | ha >> 15) + hs; } static void hstr(const char *s) { while (*s) h8(*s++); h8(0); }
static void bar(u8 y, u8 h, u8 c) { g_fill(panx, y, study ? 136 : 96, h, c); }
/* does the row have to be drawn? Its ground is then */
static u8 fresh(u8 h, u8 c) { u8 i = rn, r; h8(c); r = rc[i].y != ry || rc[i].h != h || rc[i].sum != hs || rc[i].all != ha; if (r) { rc[i].y = ry; rc[i].h = h; rc[i].sum = hs; rc[i].all = ha; bar(ry, h, c); } hs = ha = 0; if (rn < NROWS - 1) rn++; else cuts++; return r; }
#define X (panx + PX0)
static void row(const char *s, u8 c, const char *f, u8 cf, u8 bg) { u8 k, w; hstr(s); h8(c); hstr(f); h8(cf); if (fresh(9, bg)) { w = *f ? fig(0, 0, f, 0) + 4 : 0; k = text(0, 0, s, 0, 0) + w > across; if (k && text(0, 0, s, 1, 0) + w > across) cuts++; if (c) text(X, ry + 1, s, k, c); if (*f) fig(X + across - w + 4, ry + 1, f, cf); } ry += 9; }
static void rule(u8 h) { h8(77); if (fresh(h, P_PAGE)) g_fill(X, ry + (h >> 1) - 1, across, 1, P_LINE); ry += h; }
/* how far it is: part of a line */
static void progress(u16 n, u16 of) { u8 w = n >= of ? across : (u8)((u32)n * across / of); h8(78); h8(w); if (fresh(6, P_PAGE)) { g_fill(X, ry + 2, across, 2, P_LINE); if (w) g_fill(X, ry + 2, w, 2, P_GOOD); } ry += 6; }
static char fa[8], fb[8]; static u8 ca, cb;     /* a row's figures: winning chances and equity, or in fb one alone */
#define WINX (across - 37)
static void copy8(char *to) { u8 i; if (ln > 7) { cuts++; line[7] = 0; } for (i = 0; i < 8; i++) to[i] = line[i]; }
/* a play. num: a number before it, 0 none; draw 0: only how high it is */
static u8 prow(const Play *p, u8 hide, u8 c, u8 bg, u8 stripe, u8 num, u8 draw) { u8 x = num ? 18 : 0, room = across - x, tail = *fa ? 65 : *fb ? fig(0, 0, fb, 0) + 5 : 0, st = opt.styled && p->dir <= DOWN, h, y2; u16 xx; s_word(p, hide); s_coord(p); h = plan(room, tail, st) * 9; if (!draw) return h;
  hstr(coor); hstr(word); hstr(fa); hstr(fb); h8(ca); h8(cb); h8(c); h8(stripe); h8(num); h8(st);
  if (fresh(h, bg)) { xx = X; if (stripe) g_fill(panx, ry, 2, h, stripe); if (num) { s_start(); s_num(num); fig(xx + (num < 10 ? 7 : 0), ry + 1, line, P_QUIET); xx += x; }
    if (p->dir == PASS) wd(xx, ry + 1, 1, c); else { coordinate(xx, ry + 1, c); if (pmode < 2) wd(xx + COORDW, ry + 1, phow, c); else wd(xx, ry + 10, phow, c); }
    y2 = pmode == 1 ? ry + 10 : ry + 1; if (*fb) fig(X + across - fig(0, 0, fb, 0), y2, fb, cb); if (*fa) fig(X + WINX - fig(0, 0, fa, 0), y2, fa, ca); } ry += h; return h; }

/* ---- the clocks. The one that runs is lit by the palette: each of its figures has two cells of its own whose points are in 12 kinds, and the interrupt says which kinds are lit. So it goes on during a search ---- */
static u8 clocked(void) { return G.timed && !study && !G.over && side != P_TITLE; }
static u8 ckown; static s16 ckwas; static u8 tall;     /* tall: the names above the clocks */
static const u16 ckx[4] = {257, 264, 274, 281}; static u8 cko;      /* cko: with the names above them they stand 8 further right, for MAGPIE 2's number reaches the 33rd cell */
static u8 ckrow(u8 p) { return tall ? p ? 4 : 1 : p ? 2 : 0; }
static void digits(s16 v, u8 *d) { u8 m = 0, s; if (v < 0) v = -v; while (v >= 60) { v -= 60; m++; } s = v; d[0] = m / 10; d[1] = m - d[0] * 10; if (!d[0]) d[0] = 10; d[2] = s / 10; d[3] = s - d[2] * 10; }
static void ck_cells(u8 p, u8 on) { u8 i, h, r = ckrow(p); for (i = 0; i < 4; i++) for (h = 0; h < 2; h++) cell(32 + (cko >> 3) + i, r + h, on ? 3 + 2 * i + h : 1); }
static void ck_still(u8 p) { static u8 d[4]; s16 v = G.left[p]; u8 i, y = ckrow(p) * 8 + 5; ck_cells(p, 0); g_fill(256 + cko, y - 2, 32, 11, P_PAGE); digits(v, d); for (i = 0; i < 4; i++) if (d[i] < 10) g_bits(ckx[i] + cko, y, ckf + 7 * d[i], 7, P_QUIET); if (v < 0) g_fill(258 + cko, y + 3, 5, 1, P_QUIET); g_fill(271 + cko, y + 1, 2, 2, P_QUIET); g_fill(271 + cko, y + 4, 2, 2, P_QUIET); }
static void ck_runs(u8 p) { u8 i, h, k, r = ckrow(p), y = r * 8 + 5; ckown = p; ckwas = 0x7FFF; ck_cells(p, 1); g_fill(256 + cko, tall ? y - 5 : y - 4, 32, tall ? 16 : 15, 15); g_fill(271 + cko, y + 1, 2, 2, 13); g_fill(271 + cko, y + 4, 2, 2, 13);
  for (i = 0; i < 4; i++) for (h = 0; h < 2; h++) for (k = 0; k < 12; k++) g_bits(ckx[i] + cko, h ? y + 3 : y, ckp + ((h * 12 + k) << 2), h ? 4 : 3, k + 1); }
void v_clocks(void) { static u8 d[4]; u8 i; s16 v; if (!clocked()) return; if (ckown != G.turn) { if (ckown != 255) ck_still(ckown); ck_runs(G.turn); } v = G.left[G.turn]; if (v == ckwas) return; ckwas = v; ckon = 0; ckcol[0] = pals[opt.light][1][v < 0 ? P_BAD : P_TEXT]; digits(v, d); for (i = 0; i < 4; i++) ckd[i] = d[i]; if (v < 0) { g_fill(258 + cko, ckrow(ckown) * 8 + 8, 5, 1, 13); } ckdirty = 15; }
static void scores(void) { u8 p, t = clocked(), h, r = 0; tall = t && G.watched; cko = tall ? 8 : 0; h = tall ? 24 : 16;
  for (p = 0; p < 2; p++) { u8 on = G.turn == p && !G.over && !study; s16 v = side == P_MOVES ? shown[p] : G.score[p]; s_start(); s_num(v); h8(p); hstr(line); h8(on); h8(t); h8(G.watched); if (fresh(h, P_PAGE)) { u8 y = ry + 5; r |= 1 << p; if (on) bar(ry + 1, h - 1, P_SEL); g_fill(panx, ry + 1, 2, h - 1, p ? P_IT : P_ME); fig(X + across - fig(0, 0, line, 0), y, line, P_TEXT);
      text(X, y, G.watched ? p ? "MAGPIE 2" : "MAGPIE 1" : p ? "MAGPIE" : "YOU", t, P_TEXT); } ry += h; }
  if (t) { if (r || ckown == 255) { ckown = 255; ck_still(1 - G.turn); } v_clocks(); } else ckown = 255; hs = ha = 0; }
static void letters(const u8 *c, u8 col) { u8 i, j, n, m = across / 5; s_start(); for (j = 1; j < 28; j++) { i = j == 27 ? 0 : j; for (n = 0; n < c[i]; n++) { if (ln >= m) { row(line, col, "", 0, P_PAGE); s_start(); } s_ch(i ? '@' + i : '?'); } } if (ln) row(line, col, "", 0, P_PAGE); }
static u8 uns[27];
static void score_fig(s16 v) { s_start(); s_num(v); copy8(fb); *fa = 0; }
static void history(void) { u8 i, c, mine; s_start(); s_num(G.nbag); s_str(" IN BAG"); row(line, P_QUIET, "", 0, P_PAGE); if (!G.over && unseen(uns) <= across / 5) letters(uns, P_AMBER); rule(6);
  /* the newest that have room */
  { u8 room = HINTY - 1 - ry, h; for (i = G.n; i; i--) { turn_of(i - 1); score_fig(tc.p.score); h = prow(&tc.p, whose(i - 1) != you && !G.over && !G.watched, 0, 0, 0, 0, 0); if (h > room) break; room -= h; } }
  for (; i < G.n; i++) { turn_of(i); mine = whose(i) == you; c = mine || G.watched ? P_TEXT : P_QUIET; score_fig(tc.p.score); cb = c; prow(&tc.p, !mine && !G.over && !G.watched, c, P_PAGE, mine ? P_ME : P_IT, 0, 1); } }
static void menu(void) { u8 i, s; if (side == P_TITLE) ry = 4; row(mtitle, P_AMBER, "", 0, P_PAGE); rule(6); for (i = 0; i < mn; i++) { s = i == msel; hstr(mitem[i]); h8(s); if (fresh(12, s ? P_SEL : P_PAGE)) { u8 k = text(0, 0, mitem[i], 0, 0) > across; if (k && text(0, 0, mitem[i], 1, 0) > across) cuts++; if (s) g_fill(panx, ry, 2, 12, P_ME); text(X, ry + 2, mitem[i], k, s ? P_TEXT : P_QUIET); } ry += 12; } }
static const char *const gn[5] = {"BEST", "GOOD", "INACCURACY", "MISTAKE", "BLUNDER"}; static const u8 gc[5] = {P_GOOD, P_TEXT, P_AMBER, P_ORANGE, P_BAD};
/* what the turn in jc gave up: winning chances, or points if they are what it is graded by */
static void loss_fig(void) { s_start(); if ((jc.how & J_DECIDED) || (jc.how == J_SOLVED && !jc.w)) s_tenth(-(s16)(((s32)jc.p * 10 + 4) >> 3), 0); else { s_tenth(-jc.w, 0); s_ch('%'); } copy8(fb); *fa = 0; }
static void summary(void) { u8 i, g, h, from = 0; row(G.watched ? whom ? "MAGPIE 2" : "MAGPIE 1" : "YOUR GAME", P_AMBER, "", 0, P_PAGE);
  if (phase == 1) progress(done, todo); else if (summing) { u16 a = 0, b = 0, k; for (i = 0; i < G.n; i++) if (ours(i)) { turn_of(i); if (!tc.rank || jc.how == J_SOLVED) continue; k = judge_goal(jc.spare); b += k; g = i + 1 == summing; if (g && sim.arms) { a += sim.n < k ? sim.n : k; } else a += jc.n < k ? jc.n : k; } progress(a, b); } else rule(6);
  for (i = 0; i < 5; i++) { s_start(); s_num(sum.count[i]); copy8(fb); row(gn[i], gc[i], fb, sum.count[i] ? gc[i] : P_QUIET, P_PAGE); } rule(6);
  s_start(); s_tenth(sum.w, 0); s_ch('%'); copy8(fb); row("CHANCES LOST", P_TEXT, fb, P_TEXT, P_PAGE); s_start(); s_tenth((s16)(((s32)sum.lost * 10 + 4) >> 3), 0); copy8(fb); row("POINTS LOST", P_TEXT, fb, P_TEXT, P_PAGE); rule(6); if (phase == 1) return;
  row("BIGGEST MISTAKES", P_QUIET, "", 0, P_PAGE); row("WHOLE GAME", P_TEXT, "", 0, msel ? P_PAGE : P_SEL);
  /* all of them, or from the one on that lets the chosen one be seen */
  if (msel) { h = HINTY - 1 - ry; for (i = msel; i; i--) { turn_of(sum.worst[i - 1]); loss_fig(); g = prow(&tc.p, 0, 0, 0, 0, 1, 0); if (g > h) { from = i; break; } h -= g; } }
  for (i = from; i < sum.nworst; i++) { turn_of(sum.worst[i]); loss_fig(); g = grade(); cb = gc[g]; if (ry + prow(&tc.p, 0, 0, 0, 0, 1, 0) > HINTY) break; prow(&tc.p, 0, gc[g], msel == i + 1 ? P_SEL : P_PAGE, 0, sum.worst[i] + 1, 1); } }
/* what the table shows of a play */
static void arm_figs(u8 a) { *fa = 0; if (sim.n) { if (!sim.cnt[a]) { *fb = 0; return; } s_start(); s_tenth(win10(a), 0); copy8(fa); } else { s_start(); s_num(arm[a].score); copy8(fa); } s_start(); s_tenth(eq10(a), 1); copy8(fb); }
static void heads(void) { h8(sim.n != 0); h8(70); if (fresh(10, P_PAGE)) { text(X, ry + 1, "PLAY", 0, P_QUIET); if (sim.n) text(X + WINX - 18, ry + 1, "WIN%", 0, P_QUIET); else text(X + WINX - 13, ry + 1, "PTS", 0, P_QUIET); text(X + across - 9, ry + 1, "EQ", 0, P_QUIET); } ry += 10; }
static void moves(void) { u8 i, a, g, c, h, q = sim.judged; if (at >= G.n) return; s_start(); s_str("TURN "); s_num(at + 1); s_str(" OF "); s_num(G.n); row(line, P_AMBER, "", 0, P_PAGE);
  turn_of(at); if (!sim.arms) { rule(6); score_fig(tc.p.score); cb = P_TEXT; prow(&tc.p, 0, P_TEXT, P_PAGE, whose(at) == you ? P_ME : P_IT, 0, 1); return; }
  g = grade(); s_start(); if (sim.n) { s_num(sim.n); s_str(sim.n == 1 ? " ITER, " : " ITERS, "); s_num(sim.plies); s_str(sim.plies == 1 ? " PLY" : " PLIES"); row(line, P_QUIET, "", 0, P_PAGE); progress(sim.n, goal); } else { row(jc.how == J_SOLVED && !tc.bag ? "PLAYED OUT" : "BY EQUITY", P_QUIET, "", 0, P_PAGE); rule(6); }
  heads(); tight = 0; for (h = ry + 16, i = 0; i < sim.arms; i++) { *fa = 1; h += prow(&arm[i], 0, 0, 0, 0, 0, 0); if (i == q && sim.arms <= NBEST) h += prow(&arm[i], 0, 0, 0, 0, 0, 0); } tight = h > HINTY; arm_figs(q); ca = cb = P_TEXT; prow(&arm[q], 0, P_TEXT, best == 255 ? P_SEL : P_PAGE, whose(at) == you ? P_ME : P_IT, 0, 1);
  /* the play made less the first of the list, from the very figures shown */
  { s16 w, e; a = ord[0]; e = eq10(q) - eq10(a); *fa = *fb = 0; w = -32000; if (a != q && (!sim.n || (sim.cnt[q] && sim.cnt[a]))) { if (sim.n) w = win10(q) - win10(a); else if (jc.how == J_SOLVED && jc.w) w = -jc.w; if (w != -32000) { s_start(); s_tenth(w, 1); copy8(fa); } s_start(); s_tenth(e, 1); copy8(fb); }
    hstr(gn[g]); hstr(fa); hstr(fb); if (fresh(10, P_PAGE)) { text(X, ry + 1, gn[g], 0, gc[g]); if (*fa) fig(X + WINX - fig(0, 0, fa, 0), ry + 1, fa, w < 0 ? gc[g] : P_TEXT); if (*fb) fig(X + across - fig(0, 0, fb, 0), ry + 1, fb, e < 0 ? gc[g] : P_TEXT); } ry += 10; }
  rule(6); for (i = 0; i < sim.arms; i++) { a = ord[i]; if (a == q && sim.arms > NBEST) continue; arm_figs(a); c = a == q ? P_GOOD : P_TEXT; ca = cb = c; if (ry + prow(&arm[a], 0, 0, 0, 0, 0, 0) > HINTY) { cuts++; break; } prow(&arm[a], 0, c, best == a ? P_SEL : P_PAGE, 0, 0, 1); } tight = 0; }
void v_side(void) { rn = ry = 0; hs = ha = 0; if (side != P_TITLE) scores(); if (side != P_TITLE) { u8 h = study ? 4 : 3; h8(1); fresh(h, P_PAGE); ry += h; } if (side == P_HIST) history(); else if (side == P_MENU || side == P_TITLE) menu(); else if (side == P_UNSEEN) { s_start(); s_num(unseen(uns)); s_str(" UNSEEN"); row(line, P_AMBER, "", 0, P_PAGE); rule(6); letters(uns, P_TEXT); } else if (side == P_SUM) summary(); else moves();
  h8(2); if (ry < HINTY) fresh(HINTY - ry, P_PAGE); { u8 i; for (i = rn; i < NROWS; i++) rc[i].h = 0; } }

/* ---- the message, two lines beside the rack or, in the review, under the board ---- */
static u8 fits(const char *s, u8 close) { const u8 *w = close ? txbw : txaw; u8 n = 0, k = 0; for (; s[k]; k++) { n += w[s[k] - 32]; if (n > MSGW + 1) break; } return k; }
static u8 lines(const char *s, u8 close, u8 c) { static char b[LINEN]; u8 y = MSGY, k, j, bad = 0; while (*s) { while (*s == ' ') s++; if (!*s) break; k = fits(s, close); if (s[k]) { for (j = k; j && s[j] != ' '; j--) ; if (j) k = j; else bad = 1; } if (c) { if (y > MSGY + 9) { cuts++; break; } for (j = 0; j < k; j++) b[j] = s[j]; b[k] = 0; text(MSGX, y, b, close, c); } s += k; y += 9; } return bad || y > MSGY + 18; }
static void msg_clear(void) { g_fill(MSGX, MSGY, study ? 170 : 86, 17, C_PAGE); }
static const u8 mc[4] = {C_CUR, C_GOOD, C_COORD, C_LAB};
void v_msg(const char *s, u8 color) { static u16 was, wall; u16 k; hs = ha = 0; hstr(s); h8(color); h8(study); k = hs; if (k == was && ha == wall && ends[0]) { hs = ha = 0; return; } was = k; wall = ha; hs = ha = 0; ends[0] = 1; msg_clear(); lines(s, lines(s, 0, 0), mc[color]); }
/* the play that is laid and what it scores: in one line and the next, or the word by itself in the second */
void v_play_msg(const Play *p) { u8 h, st = opt.styled; const u8 room = MSGW + 1; ends[0] = 0; msg_clear(); s_word(p, 0); s_coord(p); coordinate(MSGX, MSGY, C_CUR); s_start(); s_num(p->score); s_str(p->score == 1 ? " POINT" : " POINTS"); for (h = !st; h < 3; h = st ? 3 : h + 1) if (wd(0, 0, h, 0) + COORDW <= room) { wred = C_COORD; wd(MSGX + COORDW, MSGY, h, C_CUR); wred = P_BAD; text(MSGX, MSGY + 9, line, 0, C_GOOD); return; }
  text(MSGX + COORDW, MSGY, line, 0, C_GOOD); loose = 0; for (h = !st; h < 5; h++) if (wd(0, 0, h, 0) <= room) break; if (h == 5) { h = 4; cuts++; } wred = C_COORD; wd(MSGX, MSGY + 9, h, C_CUR); wred = P_BAD; }

/* ---- what the buttons do just now, at the bottom right ---- */
static void hint(u8 k, const char *t) { u16 x = X + (k & 1 ? study ? 60 : 46 : 0); u8 y = HINTY + 2 + (k >> 1) * 9, c = P_AMBER; static char o[2]; if (!t) return; for (; *t; t++) { if (*t == ' ') { c = P_QUIET; x += 5; continue; } o[0] = *t; text(x, y, o, 0, c); x += 5; if (x > 319) cuts++; } }
enum { H_NONE, H_ASK, H_TITLE, H_MENU, H_BACK, H_END, H_STOP, H_NEW, H_RATE, H_SIM, H_SIMMING, H_MORE, H_SOLVED, H_SUM, H_SUMMORE, H_SUMBUSY, H_SWAP, H_UNSWAP, H_RACK, H_RACK2, H_ON, H_OPEN, H_ON2, H_OPEN2, H_UP2, H_WATCH, H_WAITS, H_STEPS };
static const char *const does[][4] = {{0, 0, 0, 0}, {"I CHOOSE", "II BACK", "PAD LETTER", 0}, {"I CHOOSE", 0, 0, 0}, {"I CHOOSE", "II BACK", 0, 0}, {"I BACK", 0, 0, 0}, {"PRESS ANY BUTTON", 0, "TO REVIEW", 0}, {"II STOP", 0, 0, 0}, {0, "II BACK", 0, 0},
  {"I RATE", "PAD TURN, PLAY", "II BACK", "RUN OPTIONS"}, {"I SIMULATE", "PAD TURN, PLAY", "II BACK", "RUN OPTIONS"}, {"I STOP", 0, 0, 0}, {"I MORE", "PAD TURN, PLAY", "II BACK", "RUN OPTIONS"}, {"PAD TURN, PLAY", 0, "II BACK", "RUN OPTIONS"},
  {"I LOOK", "RUN MENU", 0, 0}, {"I LOOK", "RUN MENU", "SELECT MORE", 0}, {"I LOOK", "RUN MENU", "II STOP", 0},
  {"I MARK", "II BACK", "RUN DONE", 0}, {"I UNMARK", "II BACK", "RUN DONE", 0}, {"I PLACE", "II BOARD", "RUN MENU", "SEL MIX"}, {"I PLACE", "II UNDO", "RUN PLAY", "SEL MIX"},
  {0, 0, "RUN MENU", "SEL TURN"}, {"I TILE", 0, "RUN MENU", "SEL TURN"}, {0, "II UNDO", "RUN PLAY", "SEL TURN"}, {"I TILE", "II UNDO", "RUN PLAY", "SEL TURN"}, {"I LIFT", "II UNDO", "RUN PLAY", "SEL TURN"},
  {"I PAUSE", "II STEP", "RUN MENU", "PAD PACE"}, {"I GO ON", "II STEP", "RUN MENU", "PAD PACE"}, {"I STEP", 0, "RUN MENU", "PAD PACE"}};
extern u8 stopping, ending;
void v_hint(void) { u8 h = H_NONE, i, k;
  if (asking) h = H_ASK; else if (ending) h = H_END; else if (stopping) h = H_STOP; else if (side == P_TITLE) h = H_TITLE; else if (side == P_MENU) h = H_MENU; else if (side == P_UNSEEN) h = H_BACK;
  else if (side == P_MOVES) { if (simming) h = H_SIMMING; else if (!sim.arms) h = H_RATE; else if (turn_of(at), jc.how == J_SOLVED) h = H_SOLVED; else h = sim.n && sim.n >= goal ? H_MORE : H_SIM; }
  else if (side == P_SUM) h = summing ? H_SUMBUSY : more ? H_SUMMORE : H_SUM;
  else if (focus == F_SWAP) h = used[sel] ? H_UNSWAP : H_SWAP; else if (focus == F_RACK) h = np ? H_RACK2 : H_RACK;
  else if (focus == F_BOARD) { h = np ? H_ON2 : H_ON; if (!let[0][cur]) { h++; for (k = 0; k < np; k++) if (psq[k] == cur) h = H_UP2; } }
  else if (G.watched && !G.over) h = halt ? pace == 3 ? H_STEPS : H_WAITS : H_WATCH;
  if (ends[1] == h) return; ends[1] = h; bar(HINTY, 224 - HINTY, P_PAGE); for (i = 0; i < 4; i++) hint(i, does[h][i]); }

/* nothing on the screen is known any more: options have changed. For the squares and the rack */
void v_fresh(void) { u8 i; for (i = 0; i < 240; i++) shadow[i] = NONE; for (i = 0; i < 7; i++) rshadow[i] = 255; }
/* a whole new screen */
void v_init(u8 st) { u8 x, y, i; u16 a; static char s[3]; study = st; panx = st ? 184 : 224; across = st ? 128 : 88; bx = 14; by = st ? 18 : 10; sw = st ? 11 : 14; sh = st ? 11 : 13; ckon = 0; ckown = 255; simn = 0;
  vdc_reg(5, 0x0008); vdc_reg(9, 0x10); vdc_reg(7, 0); vdc_reg(8, 0); vdc_reg(15, 0); for (y = 0; y < 28; y++) { a = (TILE0 + (u16)y * 40) << 4; rowlo[y] = a; rowhi[y] = a >> 8; }
  vce_set(5); vdc_reg(10, 0x0502); vdc_reg(11, 0x0427); vdc_reg(12, 0x1502); vdc_reg(13, 0x00DF); vdc_reg(14, 0x0003);
  g_fill(0, 0, 320, 224, 0); for (y = 0; y < 28; y++) for (x = 0; x < 40; x++) cell(x, y, x >= panx >> 3 ? 1 : (st ? (u8)(y - 23) < 3 : y > 24 && x > 16) ? 2 : 0);       /* what is beside the 40 columns and under the 28 rows nobody sees: store.c */
  g_fill(bx - 1, by - 1, sw * 15 + 1, sh * 15 + 1, C_GRID); for (i = 0; i < 15; i++) { s[0] = 'A' + i; s[1] = 0; text(bx + i * sw + ((sw - 4) >> 1) + (s[0] == 'I'), by - 9, s, 0, C_COORD); y = by + i * sh + ((sh - 7) >> 1); if (i < 9) { s[0] = '1' + i; fig(bx - 8, y, s, C_COORD); } else { s[0] = ';'; s[1] = '1' + i - 10; s[2] = 0; fig(bx - 12, y, s, C_COORD); } }
  v_fresh(); ends[0] = 0; ends[1] = 255; for (i = 0; i < NROWS; i++) rc[i].h = 0; vdc_reg(5, 0x0088); }
