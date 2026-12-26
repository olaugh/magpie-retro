/* Draws a position of a real game (../../samplepos) with dxtiles.c and writes it as a raw picture: 768 bytes of 6-bit colors, then the pixels.
   dxtest MODE(0-2) LIGHT(0-1) OPT MARK LINE OUT.raw [plain | sheet]     plain: only what MAGPIEdx's picture can show, for the comparison; sheet: every blank mark
   dxtest check                                        draws everything in every size and look into guarded memory and looks for a pixel out of place, and for wrong colors of dragged tiles and cut values of held ones
   dxtest time MODE OPT                                how long things take */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "dxtiles.h"
#ifdef __DJGPP__
#define clock uclock
#define clock_t uclock_t
#undef CLOCKS_PER_SEC
#define CLOCKS_PER_SEC UCLOCKS_PER_SEC
#endif
typedef unsigned char u8;
static const char *const prem[8] = {"4..1...4...1..4", ".3...2...2...3.", "..3...1.1...3..", "1..3...1...3..1", "....3.....3....", ".2...2...2...2.", "..1...1.1...1..", "4..1...3...1..4"};
#include "../../samplepos/samplepos.h"
/* turn 16 of a real game, and the W its player is putting down for W(EL)K */
#define POS (samplepos[0])
static char cell(int r, int q) { return (char)(r == POS.pend[0][0] && q == POS.pend[0][1] ? '@' + POS.pend[0][2] : POS.bd[r][q]); }
static int last(int r, int q) { int i; for (i = 0; i < POS.nlast; i++) if (POS.last[i][0] == r && POS.last[i][1] == q) return 1; return 0; }
/* as in ../screen/layout.c: size, the board's corner, the rack's corner and step, where the panel begins */
static const struct { int w, h, bx, by, rx, ry, rp, px; } at[3] = {{640, 480, 18, 13, 18, 437, 40, 440}, {800, 600, 22, 17, 22, 548, 50, 552}, {1024, 768, 26, 21, 26, 704, 62, 712}};
static u8 dac[768];
static void colors(int light) { memset(dac, 0, 768); memcpy(dac + 3 * DX_FIRST, dx_colors(light), 3 * DX_COUNT); memcpy(dac + 3 * DX_HEATFIRST, dx_heat_colors(), 3 * DX_HEATCOUNT); dx_heat_ready(dac); dx_shades(dac); }
static int taken(int r, int q) { return r >= 0 && r < 15 && q >= 0 && q < 15 && cell(r, q) != '.'; }
static int around(int r, int q) { int i, a = 0; for (i = 0; i < 9; i++) a |= taken(r + i / 3 - 1, q + i % 3 - 1) << i; return a; }
static void board(u8 *b, int pitch, const DxSize *z, int plain) {
  int r, q; for (r = 0; r < 15; r++) for (q = 0; q < 15; q++) { char ch = cell(r, q); u8 *p = b + r * z->pitch * pitch + q * z->pitch; int bo = prem[r > 7 ? 14 - r : r][q]; bo = bo == '.' ? 0 : bo - '0';
    if (ch != '.') dx_tile(p, pitch, z, ch >= 'a' ? (ch - 'a' + 1) | DX_BLANK : ch - '@', last(r, q) ? DX_LAST : !plain && r == POS.pend[0][0] && q == POS.pend[0][1] ? DX_PLACED : DX_TILE, 0);
    else dx_square(p, pitch, z, bo, plain ? 0 : r == POS.crow && q == POS.ccol ? DX_ACROSS : r == 13 && q == 7 ? DX_TARGET : 0);
    dx_gap(p, pitch, z, around(r, q)); }
}
/* how many pixels a tile's value has, with these flags */
static int value(const DxSize *z, int tile, int flags) {
  static u8 a[64 * 64], b[64 * 64]; int i, n = 0; dx_opt &= ~DX_NOPOINTS; dx_tile(a, 64, z, tile, 0, flags); dx_opt |= DX_NOPOINTS; dx_tile(b, 64, z, tile, 0, flags); dx_opt &= ~DX_NOPOINTS; for (i = 0; i < 64 * 64; i++) n += a[i] != b[i]; return n;
}
/* the color of the row before the last, in the middle, of a dragged tile */
static int foot(const DxSize *z, int face, int rk, int ok) { static u8 m[128 * 128]; memset(m, DX_GROUND, sizeof m); dx_drag(m, 128, 128, 128, z, 30, 30, 5, face, rk, ok); return m[(30 + (rk ? z->rh : z->sq) - 2) * 128 + 30 + (rk ? z->rw : z->sq) / 2]; }
static int check(void) {
  enum { P = 256 }; static u8 m[P * P]; static const u8 rk[7] = {5, 0, 17, DX_NONE, 13, 23, 1}; int k, o, i, f, x, y, n = 0, g, a, b, c, d; u8 *p = m + 64 * P + 64;
  for (i = 0; i < 2; i++) { colors(i);
    for (k = 0; k < 3; k++) for (o = 0; o < 16; o += 1 + 6 * (o & 1)) { const DxSize *z = &dx_size[k]; dx_opt = o; dx_mark = 0;
      for (f = 1; f < 27; f++) { a = value(z, f, 0); b = value(z, f, DX_HELD); c = value(z, f, DX_TARGET); if (!a || a != b || a != c) { printf("size %d opt %d letter %d: its value has %d pixels, held %d, outlined %d\n", k, o, f, a, b, c); return 1; } }
      for (f = 0; f < 5; f++) { a = foot(z, f & 3, 0, f < 4); b = foot(z, f & 3, 1, f < 4); if (a != b) { printf("size %d opt %d face %d: dragged, the foot is %d, in the rack's size %d\n", k, o, f, a, b); return 1; } for (g = 0; g < f; g++) if (foot(z, g, 1, 1) == b) { printf("size %d opt %d: faces %d and %d have the same foot\n", k, o, g, f); return 1; } } } }
  puts("values whole in every ring, dragged tiles of both sizes in the same colors");
#define DRAW(call, w, h, l, t, r, b, back) memset(m, back, sizeof m); call; for (y = 0; y < P; y++) for (x = 0; x < P; x++) { int in = x >= 64 - (l) && x < 64 + (w) + (r) && y >= 64 - (t) && y < 64 + (h) + (b); g = m[y * P + x]; if (in ? g < DX_FIRST || g >= DX_FIRST + DX_COUNT : g != back) { printf("size %d opt %d mark %d line %d %s: pixel %d,%d is %d\n", k, o, dx_mark, dx_line, #call, x - 64, y - 64, g); return 1; } } n++;
  for (k = 0; k < 3; k++) for (o = 0; o < 64; o++) { const DxSize *z = &dx_size[k]; colors(o >> 2 & 1); dx_opt = o; dx_mark = dx_line = 0;
    for (i = 0; i < 6; i++) for (f = 0; f < 5; f++) { DRAW(dx_square(p, P, z, i, f), z->sq, z->sq, 0, 0, 0, 0, 7) }
    for (i = 1; i < 27; i += o % 8 ? 5 : 1) for (f = 0; f < 4; f++) for (a = 0; a < 3; a++) { int fl = a == 1 ? DX_TARGET : a == 2 ? DX_HELD : 0; DRAW(dx_tile(p, P, z, i, f, fl), z->sq, z->sq, 0, 0, 0, 0, 7)
      for (dx_mark = 0; dx_mark < 5; dx_mark++) for (dx_line = 0; dx_line < (dx_mark < 2 ? 5 : 1); dx_line++) { DRAW(dx_tile(p, P, z, i | DX_BLANK, f, fl), z->sq, z->sq, 0, 0, 0, 0, 7) }
      dx_mark = dx_line = 0; }
    for (i = 0; i < 27; i += o % 8 ? 9 : 1) for (f = 0; f < 32; f += 4) { DRAW(dx_rack(p, P, z, i, f), z->rw, z->rh, z->held, z->held + z->rise, z->held, z->held, 7) }
    for (i = -1; i < 7; i++) { DRAW(dx_rack_row(p, P, z, 20, rk, i, 9), z->rw + 120, z->rh, z->held, z->held + z->rise, z->held, z->held, 7) }
    for (i = 0; i < 512; i += 7) { DRAW((dx_square(p, P, z, 0, 0), dx_gap(p, P, z, i)), z->sq, z->sq, 1, 1, 1, 1, 7) }
    for (i = 0; i < 27; i++) for (f = 0; f < 16; f++) for (dx_mark = 0; dx_mark < 5; dx_mark += 2) { int rk = f >> 2 & 1; if (!i && !rk) continue;     /* dragged: inside its box, and inside the picture, here the middle of m */
      memset(m, DX_GROUND, sizeof m); x = i * 7 - 40; y = i * 5 - 30; dx_drag(m + 60 * P + 60, P, 120, 90, z, x, y, i | (f & 8 ? DX_BLANK : 0), f & 3, rk, i % 3); dx_drag_box(z, x, y, rk, &a, &b, &c, &d); n++;
      for (y = 0; y < P; y++) for (x = 0; x < P; x++) if (m[y * P + x] != DX_GROUND && (x < 60 || x >= 180 || y < 60 || y >= 150 || x - 60 < a || x - 60 >= a + c || y - 60 < b || y - 60 >= b + d)) { printf("size %d opt %d drag %d %d: pixel %d,%d\n", k, o, i, f, x - 60, y - 60); return 1; } }
  }
  printf("%d drawings, none out of its place\n", n);
  /* the gaps come out the same in any order: a tile put on a whole board and taken away again */
  for (k = 0; k < 3; k++) { const DxSize *z = &dx_size[k]; int w = at[k].w, s = w * at[k].h; u8 *u = malloc(s), *v = malloc(s), *q; dx_opt = DX_RAISED; dx_mark = 0; memset(u, DX_GROUND, s); q = u + at[k].by * w + at[k].bx; board(q, w, z, 0); memcpy(v, u, s);
    q += 8 * z->pitch * w + 5 * z->pitch; dx_tile(q, w, z, 3, 2, 0); dx_gap(q, w, z, around(8, 5) | 16); if (!memcmp(u, v, s)) return 1; dx_square(q, w, z, 0, 0); dx_gap(q, w, z, around(8, 5)); i = memcmp(u, v, s); free(u); free(v); if (i) { puts("a tile taken away leaves a trace"); return 1; } }
  puts("a tile put down and taken away leaves no trace"); return 0;
}
/* the heat map's squares: inside their place, in the palette; filled with the entry that is the heat's; a label that stands out, of the color it should be, and none with DX_NOLABELS but the star; round corners as the plain square's */
static int heats(void) {
  enum { P = 256 }; static u8 m[P * P], q[P * P]; int k, o, b, f, x, y, i, n = 0; u8 *p = m + 64 * P + 64;
  for (i = 0; i < 2; i++) { colors(i); for (k = 0; k < 3; k++) for (o = 0; o < 64; o++) for (b = 0; b < 6; b++) for (f = 1; f <= DX_HEATS; f++) { const DxSize *z = &dx_size[k]; int s = z->sq, fill = DX_HEATFIRST + (o & DX_PLAIN ? 0 : b == DX_STAR ? 3 : b) * DX_HEATS + f - 1, ink = 0, far = 0; const u8 *c = dac + 3 * fill;
      dx_opt = o; dx_mark = dx_line = 0; memset(m, 7, sizeof m); dx_square(p, P, z, b, DX_HEAT(f)); n++; if (dx_heat_ink(f) != DX_HEATFIRST + f - 1) return 1;
      for (y = 0; y < P; y++) for (x = 0; x < P; x++) { int g = m[y * P + x], in = x >= 64 && x < 64 + s && y >= 64 && y < 64 + s; if (in ? g < DX_FIRST : g != 7) { printf("size %d opt %d bonus %d heat %d: pixel %d,%d is %d\n", k, o, b, f, x - 64, y - 64, g); return 1; }
        if (in && x > 64 + 5 && x < 64 + s - 6 && y > 64 + 5 && y < 64 + s - 6 && g != fill) { const u8 *d = dac + 3 * g; int e = abs(d[0] - c[0]) + abs(d[1] - c[1]) + abs(d[2] - c[2]); ink++; if (e > far) far = e; } }
      if (p[2 * P + s / 2] != fill || p[s / 2 * P + 1] != fill) { printf("size %d opt %d bonus %d heat %d: filled with %d, should be %d\n", k, o, b, f, p[2 * P + s / 2], fill); return 1; }
      if ((b == DX_STAR || (b && !(o & DX_NOLABELS))) ? ink < 15 || far < 55 : ink) { printf("size %d opt %d bonus %d heat %d: a label of %d pixels, %d from the square's color\n", k, o, b, f, ink, far); return 1; }
      memset(q, 7, sizeof q); dx_square(q + 64 * P + 64, P, z, b, 0); for (y = 0; y < s; y++) if ((o & DX_SHARP) && (p[y * P] == DX_GROUND) != (q[(64 + y) * P + 64] == DX_GROUND)) { printf("size %d opt %d heat %d: row %d has another corner\n", k, o, f, y); return 1; } } }
  printf("%d heated squares in their place and color, labels readable\n", n); return 0;
}
static int timing(int k, int opt) {
  const DxSize *z = &dx_size[k]; int w = at[k].w, h = at[k].h, i, j; u8 *s = malloc(w * h); clock_t t; static const u8 rk[7] = {5, 18, 0, 17, 1, 13, 23}; static const char *const what[5] = {"board", "board without gaps", "rack", "dragged tile", "dx_shades"}; static const int times[5] = {40, 40, 400, 400, 10};
  if (!s) return 1;
  dx_opt = opt; colors(1); memset(s, DX_GROUND, w * h);
  for (j = 0; j < 5; j++) { t = clock(); for (i = 0; i < times[j]; i++) { u8 *b = s + at[k].by * w + at[k].bx;
      if (j == 0) board(b, w, z, 0); else if (j == 1) { int r; for (r = 0; r < 225; r++) if (taken(r / 15, r % 15)) dx_tile(b + r / 15 * z->pitch * w + r % 15 * z->pitch, w, z, 5, 0, 0); else dx_square(b + r / 15 * z->pitch * w + r % 15 * z->pitch, w, z, r % 5, 0); }
      else if (j == 2) dx_rack_row(s + at[k].ry * w + at[k].rx, w, z, at[k].rp, rk, 1, 0); else if (j == 3) dx_drag(s, w, w, h, z, 200, 200, 7, 0, 1, 1); else dx_shades(dac); }
    t = clock() - t; printf("%s opt %d %s: %.3f ms\n", z->name, opt, what[j], 1000.0 * t / CLOCKS_PER_SEC / times[j]); }
  return 0;
}
int main(int c, char **v) {
  int m, light, plain, sheet, k, i; const DxSize *z; u8 *s, *b; FILE *f; static const u8 rack[7] = {4, 5, 20, 21, DX_NONE, DX_NONE, DX_NONE};     /* its K and P are being dragged */
  if (c == 2) return check() || heats();
  if (c == 4) return timing(atoi(v[2]), atoi(v[3]));
  if (c < 7) return 1;
  m = atoi(v[1]); light = atoi(v[2]); dx_opt = (u8)atoi(v[3]); dx_mark = (u8)atoi(v[4]); dx_line = (u8)atoi(v[5]); plain = c > 7; sheet = plain && v[7][0] == 's'; z = &dx_size[m]; colors(light);
#define W at[m].w
#define H at[m].h
  s = malloc(W * H); memset(s, DX_GROUND, W * H); b = s + at[m].by * W + at[m].bx;
  if (sheet) {                                  /* 5 marks, then the square and the circle 1 to 4 thick; lower case, upper case; a tile beside the blank on it, on the last play, being placed by either, held; on squares of 40, the board's gaps between */
    static const u8 word[6] = {1, 7 | DX_BLANK, 5 | DX_BLANK, 17 | DX_BLANK, 8 | DX_BLANK, 23 | DX_BLANK}; int r, n;
    for (r = 0; r < 13; r++) for (n = 0; n < 12; n++) { u8 *p = s + (r * (z->pitch + 5) + 4) * W + 4 + n * z->pitch + n / 6 * 8; i = n % 6; dx_mark = r < 5 ? r : (r - 5) / 4; dx_line = r < 5 ? 0 : (r - 5) % 4 + 1; dx_opt = (dx_opt & ~DX_UPPER) | (n > 5 ? DX_UPPER : 0);
      dx_tile(p, W, z, word[i], i == 2 ? 1 : i == 3 ? 2 : i == 4 ? 3 : 0, i == 5 ? DX_HELD : 0); dx_gap(p, W, z, 16 | (i ? 8 : 0) | (i < 5 ? 32 : 0)); }
  } else {
    dx_coords(b, W, z); board(b, W, z, plain);
    if (!plain) { u8 *p; int step = z->pitch, n = (W - at[m].px) / step, x0 = at[m].px + (W - at[m].px - n * step) / 2;
      dx_rack_row(s + at[m].ry * W + at[m].rx, W, z, at[m].rp, rack, 1, 1 << 3);
      /* where the panel will be: every letter, the star, the faces, the caret, a tile dragged */
      for (k = 0; k < 52; k++) { p = s + (at[m].by + k / n * step) * W + x0 + k % n * step; dx_tile(p, W, z, k < 26 ? k + 1 : (k - 25) | DX_BLANK, k % 13 == 5 ? DX_LAST : k % 13 == 8 ? DX_PLACED : k % 13 == 11 ? DX_PLACED2 : DX_TILE, 0); }
      for (k = 0; k < 52; k++) dx_gap(s + (at[m].by + k / n * step) * W + x0 + k % n * step, W, z, 16 | (k % n ? 8 : 0) | (k % n < n - 1 && k < 51 ? 32 : 0) | (k >= n ? 2 : 0) | (k + n < 52 ? 128 : 0));
      p = s + (at[m].by + 10 * step) * W + x0; dx_square(p, W, z, DX_STAR, 0); dx_square(p + step, W, z, 0, DX_TARGET); dx_square(p + 2 * step, W, z, 3, DX_TARGET); dx_tile(p + 3 * step, W, z, 5, DX_PLACED, DX_TARGET); dx_tile(p + 4 * step, W, z, 5 | DX_BLANK, DX_TILE, DX_HELD); dx_square(p + 5 * step, W, z, 4, DX_ACROSS);
      p += 2 * step * W; dx_rack(p, W, z, 1, 0); for (k = 1; k < 3; k++) dx_rack(p + k * at[m].rp, W, z, k + 1, 0); dx_caret(p, W, z, at[m].rp, 1);
      dx_drag(s, W, W, H, z, at[m].bx + 10 * step + 5, at[m].by + 11 * step + 9, 11, DX_TILE, 1, 1); dx_drag(s, W, W, H, z, at[m].bx + 12 * step + 9, at[m].by + 12 * step + 9, 16, DX_PLACED, 0, 0); dx_drag(s, W, W, H, z, W - 20, H - 30, 0, DX_TILE, 1, 1); }
  }
  f = fopen(v[6], "wb"); fwrite(dac, 1, 768, f); fwrite(s, 1, W * H, f); fclose(f); free(s); return 0;
}
