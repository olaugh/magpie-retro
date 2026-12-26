/* The Jaguar's screen behind screen/vid.h: 320 x 240 dots of 16 bits, red 5, blue 5, green 6. Everything is drawn in a picture of its own (BACK), the large areas by the blitter; vid_flush has the blitter copy what was marked
   to the one that is shown, so that nothing is ever seen half drawn */
#include <string.h>
#include "hw.h"
#include "app.h"
#include "../screen/vid.h"
#include "../screen/big.h"
#include "pad.h"
#define W 320
#define H 240
Vid vid; u16 vid_epoch; void (*vid_touch)(void); static u16 pal[48];
/* RRGGBB: the other versions' colors (common/big.c); after the board's and the panel's 16 those of the pad's buttons */
static const u32 full[2][32] = {
 {0x14161b, 0x262a34, 0x7e2a34, 0x5c3358, 0x274a90, 0x1f5a68, 0xffb0b0, 0xf0b0d0, 0xa8c8ff, 0x9adcf0, 0xefe3c8, 0x14110c, 0xf5c96a, 0xb41a1a, 0x4f8fea, 0x6c6f7c,
  0x14161b, 0x1c1f26, 0x2e3340, 0xe6e8ee, 0xa3a9b7, 0x4f8fea, 0x2a3a58, 0x5fc27a, 0xf07178, 0x5b9bd5, 0x3fa96b, 0xf5c96a, 0xf0a050, 0x14161b, 0xff7070, 0xd06a6e},
 {0xf4f5f7, 0xd9dce4, 0xf4a4a4, 0xf4c4dc, 0xa4c0f4, 0xb4e4ec, 0x8f2424, 0x7a2e4c, 0x1f4a88, 0x1f5368, 0xecd6a0, 0x14110c, 0xf5b23c, 0xb41a1a, 0x1f5fbf, 0x6c6f7c,
  0xf4f5f7, 0xffffff, 0xc3c8d2, 0x1b1e24, 0x5b6270, 0x1f5fbf, 0xc8dcfa, 0x1f7a3a, 0xb3261e, 0x375d80, 0x266540, 0x9a5c00, 0xb85000, 0xf4f5f7, 0xcc1420, 0xc03038}};
static const u32 pads[4] = {0xd23232, 0xffffff, 0x4a5060, 0xf2f4f8};     /* the plates of A, B and C, their letters; the plates of the other keys, theirs */
u16 rgb16(u8 r, u8 g, u8 b) { return (u16)(r >> 3) << 11 | (u16)(b >> 3) << 6 | g >> 2; }
static u16 of(u32 c) { return rgb16(c >> 16, c >> 8, c); }
void vid_rgb(u8 i, u8 *o) { u32 c = full[vid.light][i & 31]; o[0] = c >> 16; o[1] = c >> 8; o[2] = c; }
/* ---- what has been drawn, in units of four dots across: a few rectangles ---- */
#define NBOX 24
static struct { u8 x0, x1, y0, y1; } box_[NBOX]; static u8 nbox;
void g_mark(s16 x, s16 y, s16 w, s16 h) { u8 x0, x1, y0, y1, i, best = 0; u16 least = 0xFFFF; if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; } if (x + w > W) w = W - x; if (y + h > H) h = H - y; if (w <= 0 || h <= 0) return; x0 = x >> 2; x1 = (x + w + 3) >> 2; y0 = y; y1 = y + h;
  for (i = 0; i < nbox; i++) { u8 a0 = box_[i].x0 < x0 ? box_[i].x0 : x0, a1 = box_[i].x1 > x1 ? box_[i].x1 : x1, b0 = box_[i].y0 < y0 ? box_[i].y0 : y0, b1 = box_[i].y1 > y1 ? box_[i].y1 : y1; u16 was = (box_[i].x1 - box_[i].x0) * (box_[i].y1 - box_[i].y0), now = (a1 - a0) * (b1 - b0), more = now - was;
    if (now <= was + (x1 - x0) * (y1 - y0) + 8 || (nbox == NBOX && more < least)) { least = more; best = i + 1; if (now <= was + (x1 - x0) * (y1 - y0) + 8) break; } }
  if (best) { i = best - 1; if (x0 < box_[i].x0) box_[i].x0 = x0; if (x1 > box_[i].x1) box_[i].x1 = x1; if (y0 < box_[i].y0) box_[i].y0 = y0; if (y1 > box_[i].y1) box_[i].y1 = y1; return; }
  box_[nbox].x0 = x0; box_[nbox].x1 = x1; box_[nbox].y0 = y0; box_[nbox++].y1 = y1; }
void vid_flush(void) { u8 i; for (i = 0; i < nbox; i++) blit_copy(FRONT, BACK, (u16)box_[i].x0 << 2, box_[i].y0, (u16)(box_[i].x1 - box_[i].x0) << 2, box_[i].y1 - box_[i].y0); nbox = 0; }
/* ---- drawing ---- */
#define AT(x, y) ((u16 *)BACK + (u16)(y) * W + (x))
#define INK(x, c) pal[(c) & RAWC ? 32 + ((c) & 15) : (x) >= PANX ? 16 + ((c) & 15) : (c) & 15]
#define PANX 220
void p_fill(u16 x, u16 y, u16 w, u16 h, u16 ink) { if (!w || !h) return; g_mark(x, y, w, h); if ((u16)(w * h) >= 24) { blit_fill(BACK, x, y, w, h, ink); return; } blit_wait(); { u16 *p = AT(x, y), i; for (; h--; p += W) for (i = 0; i < w; i++) p[i] = ink; } }
void g_fill(u16 x, u16 y, u16 w, u16 h, u8 c) { p_fill(x, y, w, h, INK(x, c)); }
void p_glyph(u16 x, u16 y, const u8 *r, u8 w, u8 h, u16 ink) { u16 *p = AT(x, y); u8 st = (w + 7) >> 3, k; g_mark(x, y, w, h); blit_wait(); for (; h--; p += W) for (k = 0; k < st; k++) { u8 b = *r++; u16 *q = p + (k << 3); for (; b; b <<= 1, q++) if (b & 0x80) *q = ink; } }
void g_glyph(u16 x, u16 y, const u8 *r, u8 w, u8 h, u8 c) { p_glyph(x, y, r, w, h, INK(x, c)); }
void g_bits(u16 x, u16 y, const u8 *r, u8 h, u8 c) { g_glyph(x, y, r, 8, h, c); }
void g_char(u16 x, u16 y, const Font *f, char ch, u8 c) { u8 i = (u8)(ch - f->first); if (i < f->n) g_glyph(x, y, f->bits + (u16)i * f->size, f->w, f->h, c); }
u16 g_text(u16 x, u16 y, const char *s, u8 c) { for (; *s; s++) if (IS_PAIR(*s)) { g_char(x, y, vid.l->pair, *s, c); x += vid.l->pair->w; } else { g_char(x, y, vid.l->text, *s, c); x += vid.l->adv; } return x; }
u8 g_get(u16 x, u16 y) { return 0; }
u16 vid_ink(u8 c) { return pal[c]; }
u16 g_blocksize(u16 w, u16 h) { return w * h * 2; } void g_block(u16 x, u16 y, u16 w, u16 h, u8 *b, u8 put) { }     /* nothing floats over the picture */
/* ---- the mode ---- */
void vid_theme(u8 light) { u8 i; vid.light = light != 0; vid_epoch++; for (i = 0; i < 32; i++) pal[i] = of(full[vid.light][i]); for (i = 0; i < 4; i++) pal[32 + i] = of(pads[i]); R16(0xF00058) = pal[0]; }
u16 vid_detect(void) { vid.card = CARD_VGA; return vid.modes = 1; } u8 vid_best(void) { return 0; } void vid_leave(void) { } u16 vid_linear(void) { return 1; }
u8 vid_set(u8 m) { if (m) return 0; vid.mode = 0; vid.bpp = 8; vid.l = &layouts[0]; vid_theme(vid.light); p_fill(0, 0, W, H, pal[0]); return 1; }
