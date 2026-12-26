/* The board and the rack on the screen, and what floats over them: the mouse's pointer, a dragged tile. show() compares what each square should show with what it does show */
#include "app.h"
#include "input.h"
#include "../screen/vid.h"
#include "../screen/big.h"
#ifdef BACKBUF
#include <string.h>
#include "../dxtiles/dxtiles.h"
#define DX (vid.mode >= M_S640)
#define DZ (&dx_size[2])
#define AT(x, y) (vid_ram + (u32)(y) * L->w + (x))
#else
#define DX 0
#endif
#ifdef N64UI
#include "../wii/t3.h"
#include "../wii/pad.h"
#endif
#define L vid.l
#ifdef HEATMAP
#define HOT 0x4000U            /* in was[]: an empty square, and the low byte is its heat */
#define TILED(w) (!((w) & HOT) && ((w) & 0x9F))
#else
#define TILED(w) ((w) & 0x9F)
#endif
u8 view[240]; static u16 was[240]; static u16 rwas[7]; static u8 caretwas, all = 1, themewas;
#ifdef LAZY
static u8 sq_ok; u8 hist_ok;    /* the squares, the history: nothing has changed since they were drawn but what board() and panel() look at each time */
#define STALE sq_ok = hist_ok = 0;
#else
#define STALE
#endif
#ifdef SIMSHOW                  /* the plays a simulation makes (simshow() below): shown now; and some of their squares are not drawn yet */
static u8 simon, simlate; static void simoff(void);
u16 simlook;
#define SIMW 0x100              /* in was[]: such a tile */
#define NOSIM simon = 0;
#else
#define NOSIM
#endif
void see(void) { u8 i; STALE NOSIM for (i = 0; i < 240; i++) { view[i] = (i & 15) == 15 ? 0 : let[0][i]; if (viewn == 255 && side != P_MOVES) whole[i] = view[i]; } }
void show_all(void) { all = 1; STALE }
static u8 inplay(const Play *p, u8 i) { u8 k; if (p->dir > DOWN || i < p->sq) return 0; if (p->dir) { if ((i ^ p->sq) & 15) return 0; k = (u8)(i - p->sq) >> 4; } else { if ((i ^ p->sq) & 0xF0) return 0; k = i - p->sq; } return k < p->len ? p->t[k] : 0; }
#ifdef HEATMAP
#include "heat.h"
u8 heat_look, heat_state, heat_ply, heat_plies; u16 heat_n, heat_hot; static u8 heat_lv[240]; const char heat_title[] = "HEAT MAP";
/* the 256 color modes give a square its heat's color; the others mix two of their colors in dots (d_dots) */
#define T_HOT 14                /* the board's two colors of heat for the panel, in places that nothing else uses (everything()) */
#define T_COOL 15
extern u8 ipat[][4], iidx[32];
void heat_scale(u16 x, u16 y, u16 w, u16 h) {
#ifdef BACKBUF
  if (DX) { u16 i, r; for (i = 0; i < w; i++) for (r = 0; r < h; r++) *AT(x + i, y + r) = (u8)dx_heat_ink(i * HEATS / w + 1); g_mark(x, y, w, h); return; }
#endif
  { u8 n = w / 8, k, s; if (n > 11) n = 11; if (n < 3) n = 3; s = (u8)(w / n) & 252; if (s < 4) s = 4; if (s > 32) s = 32; for (k = 0; k < n && (k + 1) * s <= w; k++) d_dots(x + k * s, y, s, h, 1 + k * 10 / (n - 1), T_COOL, T_HOT, T_TEXT); } }
/* brings heat_lv up to the simulation. While it goes on, only when the play has had a thirtieth more samples: the colors settle, and few squares are drawn again */
static void heat_find(void) { static u8 a0 = 255, t0, p0, s0, n0; static u16 c0; u8 a = 255, i, ply, new_; const Heat *h = 0; u16 c;
  if (heat_look && !opt.noheat && hl && sim.n && sim.turn == at) { for (i = 0; i < sim.arms && a == 255; i++) if (same_play(hl, &arm[i])) a = i; if (a != 255 && !sim.cnt[a]) a = 255; }
  if (a == 255) { if (a0 != 255) { memset(heat_lv, 0, 240); a0 = 255; } heat_state = 0; return; }
  heat_plies = sim.plies; ply = opt.heatply < sim.plies ? opt.heatply : sim.plies - 1; c = sim.cnt[a]; new_ = a != a0 || at != t0 || ply != p0 || opt.heatseven != s0 || sim.plies != n0; if (!new_ && (c == c0 || (simming && c > c0 && c - c0 <= heat_n / 32))) return;
  a0 = a; t0 = at; p0 = ply; s0 = opt.heatseven; n0 = sim.plies; c0 = c; heat_ply = ply; h = heat_of(a); heat_state = h ? 1 : 2; heat_hot = heat_n = 0; if (!h) { memset(heat_lv, 0, 240); return; }
  { u32 hot = heat_levels(h, a, ply, opt.heatseven, heat_lv); u16 n = heat_n = h->turns[a][ply]; if (n) heat_hot = (u16)((hot * 1000 + n / 2) / n); } }
#endif
#ifdef HEATMAP
static u8 bonus(u8 r, u8 c);
#endif
static u16 want(u8 i) { u8 k, t = 0, kind = Q_EMPTY; u16 f = 0;
#ifdef SIMSHOW
  if (simon) { t = view[i]; k = t & (u8)~SIMSQ; return !k ? 0x8000U : k | (t & SIMSQ ? SIMW | 0x8000U : (u16)Q_TILE << 12 | 0x8000U); }        /* the play marked stands back meanwhile */
#endif
  if (hl && (k = inplay(hl, i)) != 0) { t = k; kind = Q_LAST; } else if (view[i]) { t = view[i]; kind = Q_TILE; } else for (k = 0; k < np; k++) if (psq[k] == i && !(drag.on && drag.sq == i)) { t = ptile[k]; kind = Q_PEND; }
  if (drag.on && drag.target == i) f |= 0x800; if (tarrow && cur == i && !t) f |= tarrow == 2 ? 0x600 : 0x200;
#ifdef HEATMAP
  if (!t && (heat_lv[i] || (heat_state == 1 && vid.bpp < 4 && bonus(i >> 4, i & 15)))) return HOT | heat_lv[i] | f | 0x8000U;     /* HOT and no heat: D_COLD */
#endif
  return t | (u16)kind << 12 | f | 0x8000U; }
static const u8 bonus4[64] = {4,0,0,1,0,0,0,4, 0,3,0,0,0,2,0,0, 0,0,3,0,0,0,1,0, 1,0,0,3,0,0,0,1, 0,0,0,0,3,0,0,0, 0,2,0,0,0,2,0,0, 0,0,1,0,0,0,1,0, 4,0,0,1,0,0,0,3};
static u8 bonus(u8 r, u8 c) { if (r > 7) r = 14 - r; if (c > 7) c = 14 - c; return bonus4[r << 3 | c]; }
#ifdef BACKBUF
static void gapof(u8 r, u8 c) { s16 dr, dc; int a = 0; if (r > 14 || c > 14) return; for (dr = -1; dr < 2; dr++) for (dc = -1; dc < 2; dc++) { s16 y = r + dr, x = c + dc; if (x >= 0 && y >= 0 && x < 15 && y < 15 && TILED(was[y << 4 | x])) a |= 1 << ((dr + 1) * 3 + dc + 1); } dx_gap(AT(L->bx + c * L->sw, L->by + r * L->sh), L->w, DZ, a); g_mark(L->bx + c * L->sw - 1, L->by + r * L->sh - 1, L->sw + 2, L->sh + 2); }
#endif
static void square(u8 i, u16 w) { u8 r = i >> 4, c = i & 15, t = (u8)w, kind = (u8)(w >> 12) & 3, b = bonus(r, c); u8 f = w & 0x200 ? w & 0x400 ? D_CUR | D_DOWN : D_CUR : 0;
#ifdef SIMSHOW
  if (w & SIMW) kind = Q_SIM;
#endif
#ifdef HEATMAP
  u8 heat = 0; if (w & HOT) { heat = t; t = 0; kind = Q_EMPTY; }
#elif defined BACKBUF
  enum { heat = 0 };
#endif
#ifdef BACKBUF
  if (DX) { u8 *p = AT(L->bx + c * L->sw, L->by + r * L->sh);
#ifdef N64UI                    /* the tiles are models that stand on the squares */
    if (!opt.flat) { t3_set(i, t, kind == Q_LAST ? DX_LAST : kind == Q_PEND ? DX_PLACED : DX_TILE); t = 0; }
#endif
    if (t) dx_tile(p, L->w, DZ, t, kind == Q_LAST ? DX_LAST : kind == Q_PEND ? DX_PLACED : DX_TILE, 0); else dx_square(p, L->w, DZ, i == 0x77 ? DX_STAR : b, (w & 0x800 ? DX_TARGET : 0) | (w & 0x200 ? w & 0x400 ? DX_DOWN : DX_ACROSS : 0) | DX_HEAT(heat)); g_mark(L->bx + c * L->sw, L->by + r * L->sh, L->sw, L->sh); return; }
#endif
  if (w & 0x800) f |= D_TARGET;
#ifdef HEATMAP
  d_heat = !(w & HOT) ? 0 : heat ? heat : D_COLD; d_square(r, c, t, kind, b, f); d_heat = 0;
#else
  d_square(r, c, t, kind, b, f);
#endif
  }
#if defined SIMSHOW && !defined LAZY    /* only the simulation draws single squares */
static void one(u8 i) { u16 w; if (i > 239 || (i & 15) == 15 || was[i] == (w = want(i))) return; was[i] = w; square(i, w); }
static void simmark(u8 t) { u8 i; for (i = 0; i < 240; i++) if (view[i] & SIMSQ) view[i] = t; }
static void simsquares(void) { u8 i; simlate = 0; for (i = 0; i < 240; i++) if (view[i] & SIMSQ) { if (view[i] == SIMSQ) view[i] = 0; one(i); } }
static void simoff(void) { simmark(0); simon = simlate = 0; }
#endif
#ifdef LAZY                     /* the tiles laid, the arrow and a dragged tile's target are the only squares a key can change: those of now and of the last time are looked at. All of them after see(), or with another play marked */
static void one(u8 i) { u16 w; if (i > 239 || (i & 15) == 15 || was[i] == (w = want(i))) return; was[i] = w; square(i, w); }
#ifdef SIMSHOW
static void simmark(u8 t) { u8 i; for (i = 0; i < 240; i++) if (view[i] & SIMSQ) view[i] = t; }
static void simsquares(void) { u8 i; simlate = 0; for (i = 0; i < 240; i++) if (view[i] & SIMSQ) { if (view[i] == SIMSQ) view[i] = 0; one(i); } }
/* over, for whatever reason: the turn's own board again */
static void simoff(void) { simmark(0); simon = simlate = sq_ok = 0; }
#endif
static void board(void) { static const Play *h0; static u16 s0; static u8 old[10], nold; u8 i, k; u16 s = 0;
#ifdef SIMSHOW
  if (simon && !SIM_SHOWN) simoff(); if (simlate) simsquares();
#endif
  if (hl) for (s = hl->sq + (hl->dir << 9) + (hl->len << 11), i = 0; i < 16; i++) s = s * 3 + hl->t[i];
  if (!sq_ok || hl != h0 || s != s0) { for (i = 0; i < 240; i++) one(i); sq_ok = 1; h0 = hl; s0 = s; } else for (i = 0; i < nold; i++) one(old[i]);
  for (k = i = 0; i < np; i++) old[k++] = psq[i]; if (tarrow) old[k++] = cur; if (drag.on) { if (drag.target != 255) old[k++] = drag.target; if (drag.sq != 255) old[k++] = drag.sq; } nold = k; for (i = 0; i < k; i++) one(old[i]); }
#else
static void board(void) { u8 i; u16 w, o;
#ifdef SIMSHOW
  if (simon && !SIM_SHOWN) simoff(); if (simlate) simsquares();
#endif
  for (i = 0; i < 240; i++) { if ((i & 15) == 15) continue; w = want(i); if ((o = was[i]) == w) continue; was[i] = w; square(i, w);
#ifdef BACKBUF
    if (DX && (opt.raised) && TILED(o) != TILED(w)) { s16 r, c; for (r = -1; r < 2; r++) for (c = -1; c < 2; c++) gapof((u8)((i >> 4) + r), (u8)((i & 15) + c)); }
#endif
  } }
#endif
static void rack(void) { u8 i, any = 0, caret = drag.on ? drag.caret : 255; u16 w[7]; 
#ifdef N64UI                    /* a tile that is carried along the rack: the others make room for it */
  u8 ps[7]; for (i = 0; i < 7; i++) ps[i] = i; if (caret != 255 && drag.slot < 7) { u8 to = caret > drag.slot ? caret - 1 : caret, f = drag.slot; for (; f < to; f++) ps[f] = f + 1; for (; f > to; f--) ps[f] = f - 1; ps[to] = drag.slot; } caret = 255;
#define PS(i) ps[i]
#else
#define PS(i) i
#endif
  for (i = 0; i < 7; i++) { u8 t = slot[PS(i)]; if (used[PS(i)] || (drag.on && drag.slot == PS(i))) t = 255; w[i] = t |
#ifdef N64UI
    (u16)chord << 12 |
#endif
    (held == PS(i) && t != 255 ? 256 : 0) | (rmark >> PS(i) & 1 ? 512 : 0) | (side == P_TITLE ? 2048 : 1024); if (w[i] != rwas[i]) any = 1; } if (caret != caretwas) any = 2; if (!any) return;
#ifdef BACKBUF
  if (DX) { u8 t[7], h = 255, y0 = DZ->rise + DZ->held; for (i = 0; i < 7; i++) { t[i] = (u8)w[i]; if (w[i] & 256) h = i; rwas[i] = w[i]; } { static u8 edge[1024]; u16 y, e = L->by + 15 * L->sh, lap = L->ry - y0 < e; if (lap) memcpy(edge, AT(0, e - 1), L->panx);       /* 800x600: the room a held tile's ring takes begins on the board's last line, which stays the board's */
    
    for (y = L->ry - y0; y < L->h; y++) memset(AT(L->bx - 8, y), DX_GROUND, L->rp * 7 + 16);
#ifdef N64UI
    if (!opt.flat) { t3_show_rack(side != P_TITLE); t3_rack(w, h, rmark, chord); return; }
#endif
    dx_rack_row(AT(L->rx, L->ry), L->w, DZ, L->rp, t, h == 255 ? -1 : h, rmark);
#ifdef N64UI
    if (chord) for (i = 0; i < 7; i++) if (t[i] != 255) t3_stamp(AT(L->rx + i * L->rp, L->ry), L->w, L->rh, i, chord);
#endif
    if (lap) memcpy(AT(0, e - 1), edge, L->panx); } if (caret != 255) dx_caret(AT(L->rx, L->ry), L->w, DZ, L->rp, caret); caretwas = caret; g_mark(L->rx - 8, L->ry - y0, L->rp * 7 + 16, L->h - (L->ry - y0)); return; }
#endif
  if (any == 2 && caretwas != 255 && caretwas <= 7) { u8 g = L->rp - L->rw; g_fill(L->rx + caretwas * L->rp - g, L->ry, g, L->rh, C_BG); }
  for (i = 0; i < 7; i++) if (w[i] != rwas[i]) { rwas[i] = w[i]; if (w[i] == (2048 | 255)) g_fill(L->rx + (u16)i * L->rp, L->ry, L->rw, L->rh, C_BG); /* no rack beside the title */ else d_rack(i, (u8)w[i], (w[i] & 256 ? R_SEL : 0) | (w[i] & 512 ? R_MARK : 0)); }
  if (caret != 255) { u8 g = L->rp - L->rw, m = g > 4 ? g / 2 : g; g_fill(L->rx + caret * L->rp - g + (g - m) / 2, L->ry, m, L->rh, C_BLUE); } caretwas = caret; }
/* ---- the pointer: # the edge, o the inside ---- */
static const char *const big_[] = {"#..........", "##.........", "#o#........", "#oo#.......", "#ooo#......", "#oooo#.....", "#ooooo#....", "#oooooo#...", "#ooooooo#..", "#oooooooo#.", "#ooooo#####", "#oo#oo#....", "#o##oo#....", "##..#oo#...", "....#oo#...", ".....##....", 0};
static const char *const mid_[] = {"#...........", "##..........", "#o##........", "#ooo##......", "#ooooo##....", "#ooooooo##..", "#ooooo######", "#oo#oo#.....", "###.#oo#....", "....####....", 0};
static const char *const wide_[] = {"##..............", "####............", "##oo##..........", "##oooo###.......", "##ooooooo###....", "##ooo###........", "####.#oo##......", "......####......", 0};
static const char *const tiny_[] = {"#.......", "##......", "#o#.....", "#oo#....", "#ooo#...", "#oo###..", "###o#...", "...##...", 0};
static void pointer(s16 x, s16 y) { const char *const *a = L->w == 320 ? tiny_ : L->h == 200 ? wide_ : L->h < 400 ? mid_ : big_; u8 r, k, n; u16 o = x < (s16)L->panx ? C_INK : T_BG, in = x < (s16)L->panx ? C_IVORY : T_TEXT; for (r = 0; a[r] && y + r < (s16)L->h; r++) for (k = 0; k < 2; k++) { u8 b[2]; b[0] = b[1] = 0; for (n = 0; a[r][n]; n++) if (a[r][n] == (k ? 'o' : '#') && x + n < (s16)L->w) b[n >> 3] |= 0x80 >> (n & 7); if (b[0] | b[1]) g_glyph(x, y + r, b, b[1] ? 16 : 8, 1, k ? in : o); } }
/* what floats now, its place and size; and what is under it, kept */
static struct { u8 on; s16 x, y, w, h; } ov; 
#ifdef ONLYSMALL
#define UNDER 1200
#else
#define UNDER 12000
#endif
static u8 VDATA under[UNDER];
/* called by the drawing itself (vid_touch) before it changes anything */
static void lift(void) { vid_touch = 0; if (ov.on) g_block(ov.x, ov.y, ov.w, ov.h, under, 1); ov.on = 0; }
static u8 floats(s16 *x, s16 *y, s16 *w, s16 *h) { if (drag.on) { *x = drag.x; *y = drag.y; *w = L->tw; *h = L->th; return 2; } if (!in_mouse) return 0; *x = mx < 0 ? 0 : mx >= (s16)L->w ? L->w - 1 : mx; *y = my < 0 ? 0 : my >= (s16)L->h ? L->h - 1 : my; *w = 16; *h = 17; return 1; }
#ifdef N64UI                    /* the chip draws both over the picture: t3.c */
static void drop_on(void) { t3_drag(drag.on, drag.tile, drag.slot, drag.sq); if (vid_dirty()) vid_flush(); in_roam(); }
#else
static void drop_on(void) { s16 x, y, w, h; u8 k = floats(&x, &y, &w, &h);
#ifdef BACKBUF
  if (DX) { static s16 ox, oy, ow, oh; static u8 ok_, otile; int bx, by, bw, bh; u16 r; u8 same; u8 big = !drag.tile;       /* a blank without a letter yet: only the rack's tiles have a picture for it */
    if (k == 2 && big) { x -= (DZ->rw - L->tw) / 2; y -= (DZ->rh - L->th) / 2; } if (k == 2) { dx_drag_box(DZ, x, y, big, &bx, &by, &bw, &bh); } else { bx = x; by = y; bw = w; bh = h; } if (!k) bw = bh = 0; if (bx < 0) { bw += bx; bx = 0; } if (by < 0) { bh += by; by = 0; } if (bx + bw > L->w) bw = L->w - bx; if (by + bh > L->h) bh = L->h - by; if (bw < 0) bw = 0; if (bh < 0) bh = 0;
    same = ok_ == k && ox == bx && oy == by && ow == bw && oh == bh && otile == drag.tile; if (!same) { if (ow && oh) g_mark(ox, oy, ow, oh); if (bw && bh) g_mark(bx, by, bw, bh); } ok_ = k; ox = bx; oy = by; ow = bw; oh = bh; otile = drag.tile; if (!vid_dirty()) return; if (bw && bh) g_mark(bx, by, bw, bh);
    if ((u32)bw * bh <= UNDER) for (r = 0; r < bh; r++) memcpy(under + r * bw, AT(bx, by + r), bw); if (k == 2) dx_drag(vid_ram, L->w, L->w, L->h, DZ, x, y, drag.tile, DX_PLACED, big, 1); else if (k) { vid_hush = 1; pointer(x, y); vid_hush = 0; } vid_flush(); for (r = 0; r < bh; r++) memcpy(AT(bx, by + r), under + r * bw, bw); return; }
#endif
  if (!k) return; { u8 a = vid.bpp == 2 ? 3 : 7; s16 x1; if (k == 2) { if (x < 0) x = 0; if (y < 0) y = 0; if (x + w > (s16)L->w) x = L->w - w; if (y + h > (s16)L->h) y = L->h - h; } x1 = (x + w + a) & ~a; if (x1 > (s16)L->w) x1 = L->w; ov.x = x & ~a; ov.y = y; ov.w = x1 - ov.x; ov.h = y + h > (s16)L->h ? L->h - y : h; ov.on = 1; g_block(ov.x, ov.y, ov.w, ov.h, under, 0); if (k == 2) d_loose(x, y, drag.tile); else pointer(x, y); vid_touch = lift; } }
#endif
/* ---- all of it ---- */
#ifdef BACKBUF
void dx_ready(void) { static u8 dac[768]; const u8 *c = dx_colors(vid.light); u16 i; u8 rgb[3]; for (i = 0; i < 32; i++) { vid_rgb((u8)i, rgb); dac[i * 3] = rgb[0] >> 2; dac[i * 3 + 1] = rgb[1] >> 2; dac[i * 3 + 2] = rgb[2] >> 2; } memcpy(dac + DX_FIRST * 3, c, DX_COUNT * 3); vid_dac(DX_FIRST, DX_COUNT, c);
#ifdef HEATMAP
  c = dx_heat_colors(); memcpy(dac + DX_HEATFIRST * 3, c, DX_HEATCOUNT * 3); vid_dac(DX_HEATFIRST, DX_HEATCOUNT, c); dx_heat_ready(dac);
#endif
#ifndef N64UI                   /* nothing is dragged with a pad */
  dx_shades(dac);
#endif
  }
static void dx_looks(void) { dx_opt = (SHARP ? DX_SHARP : 0) | (opt.nolabels ? DX_NOLABELS : 0) | (opt.nopoints ? DX_NOPOINTS : 0) | (opt.raised ? DX_RAISED : 0) | (opt.upper ? DX_UPPER : 0) | (opt.plain ? DX_PLAIN : 0); dx_mark = opt.mark; dx_line = opt.line; }
#endif
static void everything(void) { u16 i; vid_touch = 0; ov.on = 0; if (themewas != opt.light + 1 || vid.light != opt.light) { vid_theme(opt.light); themewas = opt.light + 1; }
#ifdef N64UI
  t3_colors(); t3_clear();
#endif
  d_opt = (opt.nolabels ? D_NOLABELS : 0) | (opt.nopoints ? D_NOPOINTS : 0) | (opt.lower ? D_LOWER : 0); for (i = 0; i < 240; i++) was[i] = 0; for (i = 0; i < 7; i++) rwas[i] = 0; caretwas = 255; g_fill(L->panx, 0, L->panw, PANBOT, 0); panel_all();
#ifdef BACKBUF
  if (DX) { u16 y; dx_ready(); dx_looks(); for (y = 0; y < L->h; y++) memset(AT(0, y), DX_GROUND, L->panx); g_mark(0, 0, L->panx, L->h); 
#ifdef N64UI
    dx_coords(AT(L->bx, L->by - (opt.flat ? 0 : 5)), L->w, DZ);       /* the tiles' faces stand higher than their squares */
#else
    dx_coords(AT(L->bx, L->by), L->w, DZ);
#endif
    all = 0; return; }
#endif
#ifdef HEATMAP
  { u8 k; iidx[16 + T_HOT] = iidx[C_RED]; iidx[16 + T_COOL] = iidx[C_AMBER]; for (k = 0; k < 4; k++) { ipat[16 + T_HOT][k] = ipat[C_RED][k]; ipat[16 + T_COOL][k] = ipat[C_AMBER][k]; } }
#endif
  g_fill(0, 0, L->panx, L->h, C_BG); d_coords(); all = 0; }
static void floating(void) { static s16 lx, ly; static u8 lk; s16 x = 0, y = 0, w, h; u8 k = floats(&x, &y, &w, &h); if (ov.on && k == lk && x == lx && y == ly) return; lift(); lx = x; ly = y; lk = k; drop_on(); }
void show(void) { if (!L) return;
#ifdef HEATMAP
  heat_find();
#endif
  if (all) everything(); board(); rack(); panel(); if (DX) drop_on(); else floating(); }
/* the pointer has moved, or the tile that is dragged: nothing else can have changed but the square and the place in the rack it would go to */
void show_float(void) { if (!L || all) { show(); return; } if (drag.on) { board(); rack(); } if (DX) drop_on(); else floating(); }
#ifdef SIMSHOW                  /* from the simulation (sim.h): the squares that this play changes. Not more often than the clock moves; what is left out then is drawn with the next play, or by show() */
#ifdef LAZY
#define UNSURE sq_ok = 0;
#define SURE sq_ok
#else
#define UNSURE
#define SURE 1
#endif
void simshow(u8 n, const Play *q) { static u16 when; u8 i, k; u16 t; 
#ifdef ROBOT
  extern void robot_sim(u8 after, u8 n); robot_sim(0, n);
#endif
  if (!n && simlook && (u16)(v_ticks() + 1 - simlook) > 300) simlook = 0; if (!SIM_SHOWN) return; if (!n) { if (!simon) { simon = 1; UNSURE board(); } simmark(SIMSQ); } else if (!simon) return;
  if (q->dir <= DOWN) for (k = 0, i = q->sq; k < q->len; k++, i += q->dir ? 16 : 1) if (q->t[k]) view[i] = q->t[k] | SIMSQ;
  t = v_ticks(); if (t == when || all) simlate = 1; else { when = t; if (SURE) simsquares(); else board(); if (DX) drop_on(); else floating(); }
#ifdef ROBOT
  robot_sim(1, n);
#endif
  }
#endif
/* ---- what is where ---- */
u8 hit_square(s16 x, s16 y) { s16 c = (x - (s16)L->bx), r = (y - (s16)L->by); if (c < 0 || r < 0) return 255; c /= L->sw; r /= L->sh; return c > 14 || r > 14 ? 255 : (u8)(r << 4 | c); }
u8 hit_slot(s16 x, s16 y) { s16 c = x - (s16)L->rx; if (c < 0 || y < (s16)L->ry - 2) return 255; c /= L->rp; return c > 6 ? 255 : (u8)c; }
u8 rack_gap(s16 m, u8 from) { s16 a = L->rx + L->rw / 2; u8 i, s = from; for (i = from + 1; i < 7; i++) { if (m > a + (s16)(2 * i - 1) * L->rp / 2) s = i + 1; else break; } for (i = from; i--; ) { if (m < a + (s16)(2 * i + 1) * L->rp / 2) s = i; else break; } return s == from ? 255 : s; }
