/* The same random drawings on the machine and on the host: rnd_run draws with pix_fill and pix_glyph, whatever they are there */
#include "draw.h"
static u32 seed; static u16 rnd(u16 n) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (u16)(seed >> 8) % n; }
static u8 __attribute__((aligned(2))) gb[512];
void rnd_run(u32 s, u16 n) { u16 i, x, y, w = dst->w, h = dst->h; static const Font *const fs[] = {&f_text8x14, &f_pts5x7v, &f_text640, &f_crd640, &f_tile640, &f_pts640, &f_rack640}; seed = s; for (i = 0; i < 512; i++) { gb[i] = rnd(256); gb[i] &= rnd(256); }
  while (n--) { u8 k = rnd(48), t = rnd(8); if (dst->planes == 4) k &= 31;
    if (t < 3) { u16 fw = 1 + rnd(t ? 40 : w), fh = 1 + rnd(t == 1 ? 6 : h); x = rnd(w - fw + 1); y = rnd(h - fh + 1); pix_fill(x, y, fw, fh, &inks[k]); }
    else if (t < 6) { const Font *f = fs[rnd(7)]; u8 g = rnd(f->n); x = rnd(w - f->w + 1); y = rnd(h - f->h + 1); pix_glyph(x, y, f->bits + g * f->size, f->stride, f->w, f->h, &inks[k], 0); }
    else { u8 gw = 1 + rnd(48), gh = 1 + rnd(40), st = gw <= 8 ? 1 : (gw + 15) / 16 * 2; static u8 __attribute__((aligned(2))) b[6 * 41]; /* random bits, none outside the width */
      u16 o = rnd(256); for (y = 0; y < gh; y++) for (x = 0; x < st; x++) { s16 left = gw - 8 * x; u8 v = gb[(o + y * st + x) & 511]; if (left <= 0) v = 0; else if (left < 8) v &= 0xFF << (8 - left); b[y * st + x] = v; }
      x = rnd(w - gw + 1); y = rnd(h - gh + 1); if (t == 7 && inks[k].solid) { u8 g = rnd(dst->planes == 4 ? 32 : 48); pix_fill(x, y, gw, gh, &inks[g]); pix_glyph(x, y, b, st, gw, gh, &inks[k], &inks[g]); } else pix_glyph(x, y, b, st, gw, gh, &inks[k], 0); } } }
/* the four kinds of picture, in memory with 64 bytes of guard at each end; returns the bytes used */
u32 rnd_surf(Surf *s, u8 *mem, u8 kind) { u8 p; static const u8 np[4] = {1, 2, 4, 4}; s->w = 640; s->h = 64; s->planes = np[kind]; s->inter = kind == 1 || kind == 2; s->step = s->inter ? 2 * s->planes : 2; s->line = kind == 3 || kind == 0 ? 80 : 80 * s->planes; for (p = 0; p < 4; p++) s->pl[p] = mem + 64 + (s->inter ? 2 * p : 5120UL * p); return 128 + 5120UL * s->planes; }
u32 rnd_crc(const u8 *p, u32 n) { u32 a = 1, b = 0; while (n--) { a += *p++; if (a >= 65521) a -= 65521; b += a; if (b >= 65521) b -= 65521; } return b << 16 | a; }
