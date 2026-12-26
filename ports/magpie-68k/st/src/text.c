/* A copy of tools/draw/text.c.
   The consoles' drawing calls: colors to inks, letters from fonts */
#include "draw.h"
#include "pix.h"
extern u16 selx, sely, selr, selb;      /* the last selected line drawn: with 2 or 4 colors text on it takes other colors */
#define T_SEL 6
static u8 ink(u16 x, u16 y, u8 c) { if (x < lay->panx) return c; c |= 16; if (vid.bpp < 4 && selr > x && x >= selx && y >= sely && y < selb) c += 16; return c; }
void g_fill(u16 x, u16 y, u16 w, u16 h, u8 c) { if (!w || !h) return;
  if (vid.bpp < 4 && x >= lay->panx) { if (c == T_SEL) { selx = x; sely = y; selr = x + w; selb = y + h; c = 16 + T_SEL; } else { u8 i = ink(x, y, c); if (w > 8 && y < selb && y + h > sely && x < selr) { selr = 0; i = 16 + c; } c = i; } } else c = ink(x, y, c);
  pix_fill(x, y, w, h, &inks[c]); }
void g_glyph(u16 x, u16 y, const u8 *rows, u8 stride, u8 w, u8 h, u8 c) { pix_glyph(x, y, rows, stride, w, h, &inks[ink(x, y, c)], 0); }
void g_bits(u16 x, u16 y, const u8 *rows, u8 h, u8 c) { pix_glyph(x, y, rows, 1, 8, h, &inks[ink(x, y, c)], 0); }
void g_char(u16 x, u16 y, const Font *f, char ch, u8 c) { u8 i = (u8)(ch - f->first); if (i < f->n) pix_glyph(x, y, f->bits + MULU(i, f->size), f->stride, f->w, f->h, &inks[ink(x, y, c)], 0); }
void g_charon(u16 x, u16 y, const Font *f, char ch, u8 c, u8 under) { u8 i = (u8)(ch - f->first); if (i < f->n) pix_glyph(x, y, f->bits + MULU(i, f->size), f->stride, f->w, f->h, &inks[ink(x, y, c)], &inks[ink(x, y, under)]); }
u8 cuts; char cutword[33]; u16 cutroom;       /* a test looks at them: text that did not fit any way (and never goes past the screen's edge) */
/* where the cell is only as wide as the letter (320x200: M, W) one more column */
#define WIDE_(ch) (lay->adv == 5 && ((ch) == 'M' || (ch) == 'W'))
#define STEP(ch) (IS_PAIR(ch) ? lay->pair->w : lay->adv + WIDE_(ch))
u16 g_width(const char *s) { u16 n = 0; for (; *s; s++) n += STEP(*s); return n; }
u16 g_text(u16 x, u16 y, const char *s, u8 c) { const char *s0 = s; const Font *f = lay->text, *p = lay->pair; u8 i; const Ink *k = &inks[ink(x, y, c)];
  for (; *s; x += STEP(*s), s++) { u8 pr = IS_PAIR(*s); if (x + (pr ? p->w - 1 : f->w) > lay->w) { u8 n; cuts = 1; cutroom = y; for (n = 0; n < 32 && s0[n]; n++) cutword[n] = s0[n]; cutword[n] = 0; break; }
    if (pr) pix_glyph(x, y, p->bits + MULU((u8)(*s - '['), p->size), p->stride, p->w, p->h, k, 0); else if (*s != ' ' && (i = (u8)(*s - f->first)) < f->n) pix_glyph(x, y, f->bits + MULU(i, f->size), f->stride, f->w, f->h, k, 0); } return x; }
u8 g_ink(const Font *f, char ch, u8 *w) { u8 i = (u8)(ch - f->first), m = 0, s = 0, n = 0; const u8 *b; if (i >= f->n) { *w = 0; return 0; } b = f->bits + MULU(i, f->size); for (i = f->h; i; i--) m |= *b++; if (!m) { *w = 2; return 0; } while (!(m & 0x80)) { m <<= 1; s++; } while (m) { m <<= 1; n++; } *w = n; return s; }
u16 g_tight(u16 x, u16 y, const char *s, u8 c, u8 draw) { u16 x0 = x; u8 w, o; for (; *s; s++) { if (IS_PAIR(*s)) { if (draw) g_char(x, y, lay->pair, *s, c); x += lay->pair->w; continue; } o = g_ink(lay->text, *s, &w); if (draw && *s != ' ') g_char(x - o, y, lay->text, *s, c); x += w + 1; } return x > x0 ? x - x0 - 1 : 0; }
u8 g_get(u16 x, u16 y) { return pix_get(x, y); }
