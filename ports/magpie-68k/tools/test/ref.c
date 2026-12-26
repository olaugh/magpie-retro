/* On the host: the reference, pixel by pixel, against the C loops; prints the sums the machines must give. ref dump W H KIND LIGHT PLANES files: a screen's memory as a PPM */
#include "draw.h"
#include "mach.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
Surf scr; void m_palette(const u16 *r, u8 n) { (void)r; (void)n; }
void rnd_run(u32 s, u16 n); u32 rnd_surf(Surf *s, u8 *mem, u8 kind); u32 rnd_crc(const u8 *p, u32 n);
static u8 useref;
static void pset(u16 x, u16 y, const Ink *k) { const Surf *s = dst; u8 p; if (x >= s->w || y >= s->h) { printf("OUTSIDE %d %d\n", x, y); exit(1); } for (p = 0; p < s->planes; p++) { u8 *q = s->pl[p] + (u32)y * s->line + (x >> 4) * s->step + (x >> 3 & 1), m = 0x80 >> (x & 7); if (k->p[y & 3][p] >> (15 - (x & 15)) & 1) *q |= m; else *q &= ~m; } }
void c_fill(u16, u16, u16, u16, const Ink *); void c_glyph(u16, u16, const u8 *, u8, u8, u8, const Ink *, const Ink *);
void pix_fill(u16 x, u16 y, u16 w, u16 h, const Ink *k) { u16 i, j; if (!useref) { c_fill(x, y, w, h, k); return; } for (j = 0; j < h; j++) for (i = 0; i < w; i++) pset(x + i, y + j, k); }
void pix_glyph(u16 x, u16 y, const u8 *s, u8 st, u8 w, u8 h, const Ink *k, const Ink *under) { u16 i, j; if (!useref) { c_glyph(x, y, s, st, w, h, k, under); return; } for (j = 0; j < h; j++) for (i = 0; i < w; i++) if (s[j * st + (i >> 3)] >> (7 - (i & 7)) & 1) pset(x + i, y + j, k); }
int main(int argc, char **argv) { u8 kind, light; int bad = 0; int n = argc > 1 ? atoi(argv[1]) : 400; static u8 a[2][65536] __attribute__((aligned(4)));
  for (kind = 0; kind < 4; kind++) for (light = 0; light < 2; light++) { Surf s; u32 used; dst = &s; for (useref = 0; useref < 2; useref++) { memset(a[useref], 0xA5, 65536); used = rnd_surf(&s, a[useref], kind); memset(a[useref] + 64, 0, used - 128); vid.bpp = s.planes; scr = s; d_theme(light); rnd_run(12345 + kind * 100 + light, n); }
      printf("kind %d light %d crc %08x\n", kind, light, rnd_crc(a[1], used)); if (memcmp(a[0], a[1], 65536)) { printf("THE C LOOPS DIFFER\n"); bad = 1; } }
  return bad; }
