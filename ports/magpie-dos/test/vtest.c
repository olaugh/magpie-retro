/* The same drawing on a plain bitmap, one byte a pixel, and on the card; then every pixel is read back from video memory and compared.
   vtest [modes, as digits; default all] [b: no linear frame buffer] [r: no raw pictures] [o: no labels, no points]. Writes TEST.OUT, and D0D.RAW (mode 0, dark) and so on, and the other positions, dark, as D01.RAW: 768 bytes of palette, then the pixels read back */
#include <stdio.h>
#include <stdlib.h>
#include "vid.h"
#ifdef BIGMODES
#define BANDPIX 786432UL           /* a whole screen; the 16-bit program does it in strips */
#else
#define BANDPIX 40960U
#endif
static u8 VDATA band[BANDPIX]; static u16 b0, b1, bw; static u32 rs; static u16 R(u16 n) { rs = rs * 1103515245UL + 12345; return (u16)(rs >> 16) % n; }
static u32 outside;
void tap_fill(u16 x, u16 y, u16 w, u16 h, u8 ink) { u16 i, j; if (x + w > vid.l->w || y + h > vid.l->h) outside++; for (j = y; j < y + h; j++) if (j >= b0 && j < b1) for (i = x; i < x + w; i++) band[(u32)(j - b0) * bw + i] = ink_pixel(ink, i, j); }
void tap_glyph(u16 x, u16 y, const u8 VDATA *r, u8 w, u8 h, u8 ink) { u16 i, j; u8 st = (w + 7) / 8; for (j = 0; j < h; j++) for (i = 0; i < st * 8U; i++) if (r[j * st + i / 8] >> (7 - i % 8) & 1) { if (x + i >= vid.l->w || y + j >= vid.l->h) { outside++; continue; } if (y + j >= b0 && y + j < b1) band[(u32)(y + j - b0) * bw + x + i] = ink_pixel(ink, x + i, y + j); } }
void demo(void); extern u8 demo_scene;
static u32 seed; static u8 rnd[64];
static void noise(void) { u16 n, x, y, w, h; rs = seed; vid_theme(vid.light); g_fill(0, 0, vid.l->w, vid.l->h, 0); for (n = 0; n < 1500; n++) { u8 c = R(16), i; switch (R(4)) {
    case 0: w = 1 + R(R(3) ? 40 : vid.l->w / 2); h = 1 + R(R(3) ? 20 : vid.l->h / 3); x = R(vid.l->w - w + 1); y = R(vid.l->h - h + 1); g_fill(x, y, w, h, c); break;
    case 1: h = 1 + R(16); for (i = 0; i < h; i++) rnd[i] = R(256); g_bits(R(vid.l->w - 7), R(vid.l->h - h + 1), rnd, h, c); break;
    case 2: w = 1 + R(40); h = 1 + R(12); for (i = 0; i < 60; i++) rnd[i] = R(3) ? R(256) : 0; for (i = 0; i < h; i++) if (w & 7) rnd[(i + 1) * ((w + 7) / 8) - 1] &= 0xFF00 >> (w & 7); g_glyph(R(vid.l->w - w + 1), R(vid.l->h - h + 1), rnd, w, h, c); break;
    case 3: g_text(R(vid.l->w - 16 * vid.l->adv), R(vid.l->h - vid.l->text->h + 1), "MAGPIE 12-[^`", c); break; } } }
static u32 compare(void (*draw)(void), FILE *raw) { u32 bad = 0; u16 y, x, n = BANDPIX / vid.l->w; bw = vid.l->w; for (b0 = 0; b0 < vid.l->h; b0 = b1) { b1 = b0 + n; if (b1 > vid.l->h) b1 = vid.l->h; draw(); for (y = b0; y < b1; y++) for (x = 0; x < bw; x++) { u8 g = g_get(x, y); if (g != band[(u32)(y - b0) * bw + x]) bad++; if (raw) fputc(g, raw); } } return bad; }
static void palette(FILE *f) { u16 i; static const u8 c4[4][3] = {{0, 0, 0}, {0x55, 0xFF, 0xFF}, {0xFF, 0x55, 0x55}, {255, 255, 255}}; for (i = 0; i < 256; i++) { u8 r = 0, g = 0, b = 0; if (vid.bpp == 1) r = g = b = i ? 255 : 0; else if (vid.bpp == 2) { r = c4[i & 3][0]; g = c4[i & 3][1]; b = c4[i & 3][2]; }
    else { u8 q[3]; vid_rgb((u8)i, q); r = q[0]; g = q[1]; b = q[2]; }
    fputc(r, f); fputc(g, f); fputc(b, f); } }
int main(int c, char **v) { u8 m, s, raws = 1, light, any = 0; const char *want = "01234567"; FILE *o = fopen("TEST.OUT", "w"); static char res[2400]; u16 rn = 0; char name[20]; u32 bad, total = 0;
  if (c > 1) want = v[1]; if (c > 2) for (s = 0; v[2][s]; s++) { if (v[2][s] == 'b') vid_banked = 1; if (v[2][s] == 'r') raws = 0; if (v[2][s] == 'o') d_opt = D_NOLABELS | D_NOPOINTS; }
  vid_detect(); fprintf(o, "card %d, modes %02X, best %d\n", vid.card, vid.modes, vid_best());
  for (; *want; want++) { m = *want - '0'; if (!vid_set(m)) { rn += sprintf(res + rn, "mode %d: not on this card\n", m); total++; continue; } any++; bad = 0; outside = 0;
    for (s = 0; s < 4; s++) { vid.light = s & 1; seed = 77 + s * 1000 + m; bad += compare(noise, 0); } rn += sprintf(res + rn, "mode %d %s%s: noise %lu wrong, %lu outside;", m, vid.l->name, m > M_VGA ? vid_linear() ? " linear" : " banked" : "", (unsigned long)bad, (unsigned long)outside); total += bad;
    for (light = 0; light < 2; light++) { FILE *f = 0; vid_theme(light); outside = 0; if (raws) { sprintf(name, "D%d%c.RAW", m, light ? 'L' : 'D'); f = fopen(name, "wb"); palette(f); } bad = compare(demo, f); if (f) fclose(f); total += bad; rn += sprintf(res + rn, " %s %lu wrong, %lu outside%s", light ? "light" : "dark", (unsigned long)bad, (unsigned long)outside, light ? "\n" : ";"); }
    vid.light = 0; vid_theme(0); for (s = 1; s < 3; s++) { FILE *f = 0; demo_scene = s; outside = 0; if (raws) { sprintf(name, "D%d%d.RAW", m, s); f = fopen(name, "wb"); palette(f); } bad = compare(demo, f); if (f) fclose(f); total += bad; rn += sprintf(res + rn, " position %d: %lu wrong, %lu outside%s", s + 1, (unsigned long)bad, (unsigned long)outside, s > 1 ? "\n" : ";"); } demo_scene = 0; }
  vid_leave(); fprintf(o, "%s%s: %d modes, %lu wrong pixels\nEND\n", res, total ? "FAILED" : "PASSED", any, (unsigned long)total); fclose(o); fputs(res, stdout); return total != 0; }
