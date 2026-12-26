/* MAGPIEdx's squares and tiles: see dxtiles.h and DXTILES.md. A shape is a letter, a number, a mark, an arrow or a rounded corner; its levels 0 to 15 are looked up in a ramp from the color behind it to its own.
   A raised tile's sheen is in BANDS bands of rows, each with ramps of its own. */
#include <string.h>
#include "dxtiles.h"
#include "dxdata.h"
typedef unsigned char u8;
typedef const u8 (*Ramps)[16];
u8 dx_opt, dx_mark, dx_line;
static const u8 (*ramp_)[16] = dx_ramp[0], *tiles_ = dx_face[0];                /* the theme's, set by dx_colors */
static const u8 english[27] = {0, 1, 3, 3, 2, 1, 4, 2, 4, 1, 8, 5, 1, 3, 1, 1, 3, 10, 1, 1, 1, 1, 4, 4, 8, 4, 10};
const u8 *dx_points = english;
#define SHAPE(i) (&dx_shape[i][dx_opt & DX_SHARP])
#define UP (dx_opt & DX_RAISED)
static const u8 flat[64];                       /* a flat tile, and a square, is all band 0 */
static Ramps ramps(int kind, int i) { return UP ? ramp_ + dx_kind[1][kind] + (kind >= R_INK && kind <= R_DISCMARK ? i * BANDS : i) : ramp_ + dx_kind[0][kind] + i; }
static const u8 *ramp(int kind, int i) { return ramps(kind, i)[0]; }
/* the band of each row of a tile */
static const u8 *bands(const DxSize *z, int rk) { return UP ? dx_rows + z->band[rk] + (dx_opt & DX_SHARP ? rk ? z->rh : z->sq : 0) : flat; }

/* only over the ramps' own background, so a value never cuts into its letter */
static void shape(u8 *p, int pitch, int i, Ramps rs, const u8 *band) {
  const DxShape *s = SHAPE(i); const u8 *b = dx_bits + s->at; int h, x; u8 v, m;
  p += s->y * pitch + s->x; if (s->y > 0) band += s->y;
  for (h = 0; h < s->h; h++, p += pitch) {
    const u8 *r = rs[band[h]]; u8 back = r[0];
    if (dx_opt & DX_SHARP) { u8 c = r[15]; for (x = 0; x < s->w; x += 8) for (v = *b++, m = 0; v; m++, v <<= 1) if (v & 0x80 && p[x + m] == back) p[x + m] = c; }
    else for (x = 0; x < s->w; x += 2) {
      v = *b++; if (!v) continue;
      if (v >> 4 && p[x] == back) p[x] = r[v >> 4];
      if (v & 15 && p[x + 1] == back) p[x + 1] = r[v & 15];
    }
  }
}
#define LEVEL(b, x, sharp) ((sharp) ? (b)[(x) >> 3] << ((x) & 7) & 0x80 ? 15 : 0 : (x) & 1 ? (b)[(x) >> 1] & 15 : (b)[(x) >> 1] >> 4)
#define STRIDE(w, sharp) ((sharp) ? ((w) + 7) >> 3 : ((w) + 1) >> 1)
/* the arrow down is the arrow across, turned over the diagonal */
static void turned(u8 *p, int pitch, int i, const u8 *r) {
  const DxShape *s = SHAPE(i); const u8 *b = dx_bits + s->at; int h, x, v, sharp = dx_opt & DX_SHARP, st = STRIDE(s->w, sharp);
  p += s->x * pitch + s->y;
  for (h = 0; h < s->h; h++, b += st) for (x = 0; x < s->w; x++) { v = LEVEL(b, x, sharp); if (v) p[x * pitch + h] = r[v]; }
}
/* a filled box with round corners: r[0] outside them, r[15] inside; or inside, if in is given, a color for each row */
static void box(u8 *p, int pitch, int w, int h, int corner, const u8 *r, Ramps in, const u8 *band) {
  const DxShape *s = SHAPE(corner); const u8 *b = dx_bits + s->at; int n = s->w, x, y, v, sharp = dx_opt & DX_SHARP, st = STRIDE(n, sharp); u8 *q = p, *e = p + (h - 1) * pitch, c, d;
  for (y = 0; y < h; y++, q += pitch) memset(q, in ? in[band[y]][0] : r[15], w);
  for (y = 0; y < n; y++, p += pitch, e -= pitch, b += st) {
    c = in ? in[band[y]][0] : r[15]; d = in ? in[band[h - 1 - y]][0] : r[15];
    for (x = 0; x < n; x++) { v = LEVEL(b, x, sharp); if (v < 15) p[x] = p[w - 1 - x] = e[x] = e[w - 1 - x] = r[v]; else { p[x] = p[w - 1 - x] = c; e[x] = e[w - 1 - x] = d; } }
  }
}
/* the face of a tile with nothing on it, ring wide a frame in the accent just inside. A raised one has its light edge and dark foot from dx_face, but not in a ring */
static void face_(u8 *p, int pitch, const DxSize *z, int rk, int face, int ring) {
  int w = rk ? z->rw : z->sq, h = rk ? z->rh : z->sq, corner = rk ? z->crack : z->ctile, n = z->n[rk], x, y; const u8 *t;
  if (ring) { box(p, pitch, w, h, corner, ramp(R_GACC, 0), 0, 0); box(p + ring * (pitch + 1), pitch, w - 2 * ring, h - 2 * ring, rk ? z->crackin : z->cin, ramp(R_ACCFACE, face), ramps(R_INK, face), bands(z, rk) + ring); return; }
  if (!UP) { box(p, pitch, w, h, corner, ramp(R_GFACE, face), 0, 0); return; }
  t = tiles_ + z->face[rk] + (2 * face + (dx_opt & DX_SHARP)) * h * (n + 1);
  for (y = 0; y < h; y++, p += pitch, t += n + 1) { for (x = 0; x < n; x++) p[x] = p[w - 1 - x] = t[x]; memset(p + n, t[n], w - 2 * n); }
}
/* a blank's square, k thick */
static void frame(u8 *p, int pitch, const DxSize *z, int k, Ramps rs, const u8 *band) {
  int i = z->inset, n = z->sq - 2 * i, x, y, m, v, sharp = dx_opt & DX_SHARP; const DxShape *s = SHAPE(z->cframe + k - 1); int c = s->w, st = STRIDE(c, sharp); const u8 *b = dx_bits + s->at, *r, *q;
#define SET(a, v) if (p[a] == r[0]) p[a] = r[v];
  p += i * (pitch + 1); band += i;
  for (y = 0; y < n; y++, p += pitch) {
    r = rs[band[y]]; m = y < n - 1 - y ? y : n - 1 - y; q = b + m * st;
    if (m < c) for (x = 0; x < c; x++) { v = LEVEL(q, x, sharp); if (v) { SET(x, v) SET(n - 1 - x, v) } }
    else for (x = 0; x < k; x++) { SET(x, 15) SET(n - 1 - x, 15) }
    if (m < k) for (x = c; x < n - c; x++) SET(x, 15)
  }
}
/* letter, blank's mark and value. A dragged tile, bare, has only its letter, in the color the mark gives it. In a ring the value moves to the left, to leave a pixel free */
static void letter(u8 *p, int pitch, const DxSize *z, int tile, int face, int bare, int ring) {
  int t = tile & 31, blank = tile & DX_BLANK, l = t - 1 + (blank && !(dx_opt & DX_UPPER) ? 26 : 0), k = dx_line > 4 ? 4 : dx_line; const u8 *band = bands(z, 0); Ramps mark;
  int d = dx_opt & DX_NOPOINTS || (blank && dx_mark == DX_INSET) ? 3 : 0; u8 *lp = p + d * pitch; const u8 *lb = band + d;    /* no number under it, and a blank's square starts in the letters' first row */
  if (!blank) { shape(lp, pitch, z->let + l, ramps(R_INK, face), lb); if (!bare && !(dx_opt & DX_NOPOINTS)) { const DxShape *s = SHAPE(z->val + dx_points[t]); int in = ring ? ring + 1 - (z->sq - s->x - s->w) : 0; shape(p - (in > 0 ? in : 0), pitch, z->val + dx_points[t], ramps(R_VALUE, face), band); } return; }
  if (dx_mark == DX_TINT) { shape(lp, pitch, z->let + l, ramps(R_INK, face), lb); return; }
  mark = ramps(R_MARK, face);
  if (dx_mark == DX_INSET) { if (!bare) frame(p, pitch, z, k ? k : z->stroke, mark, band); shape(lp, pitch, z->let + l, ramps(R_INK, face), lb); }
  else if (bare || dx_mark == DX_COLOR) { shape(lp, pitch, z->let + l, mark, lb); if (!bare && !(dx_opt & DX_NOPOINTS)) shape(p, pitch, z->val, mark, band); }       /* its points: none */
  else if (dx_mark == DX_DISC) { shape(p, pitch, z->disc, ramps(R_DISC, face), band); shape(p, pitch, z->slet + l, ramps(R_DISCMARK, face), band); }
  else { shape(p, pitch, z->slet + l, mark, band); shape(p, pitch, z->circle + (k ? k : z->cstroke) - 1, mark, band); }
}
static void rackletter(u8 *p, int pitch, const DxSize *z, int tile, int face, int bare) {
  const u8 *band = bands(z, 1);
  if (!tile || tile & DX_BLANK) { shape(p, pitch, z->rlet + 26, ramps(R_MARK, face), band); return; }
  shape(p, pitch, z->rlet + tile - 1, ramps(R_INK, face), band);
  if (!bare && !(dx_opt & DX_NOPOINTS)) shape(p, pitch, z->rval + dx_points[tile], ramps(R_VALUE, face), band);
}

#include "dxheat.h"
void dx_square(u8 *p, int pitch, const DxSize *z, int bonus, int flags) {
  int star = bonus == DX_STAR, b = star ? 3 : bonus, c = dx_opt & DX_PLAIN ? 0 : b, r = flags & (DX_ACROSS | DX_DOWN) ? z->ring : flags & DX_TARGET ? 2 : 0;
  if (flags >> 8) { heated(p, pitch, z, bonus, flags >> 8); return; }
  if (!r) box(p, pitch, z->sq, z->sq, z->csq, ramp(R_GSQ, c), 0, 0);
  else { box(p, pitch, z->sq, z->sq, z->csq, ramp(R_GACC, 0), 0, 0); box(p + r * (pitch + 1), pitch, z->sq - 2 * r, z->sq - 2 * r, z->csqin, ramp(R_ACCSQ, c), 0, 0); }
  if (flags & DX_DOWN) turned(p, pitch, z->arrow, ramp(R_SQACC, c));
  else if (flags & DX_ACROSS) shape(p, pitch, z->arrow, ramps(R_SQACC, c), flat);
  else if (star) shape(p, pitch, z->star, ramps(R_LABEL, c), flat);
  else if (b && !(dx_opt & DX_NOLABELS)) shape(p, pitch, z->lab + b - 1, ramps(R_LABEL, c), flat);
}
void dx_tile(u8 *p, int pitch, const DxSize *z, int tile, int face, int flags) {
  int ring = flags & DX_HELD ? z->inset > 2 ? 3 : 2 : flags & DX_TARGET ? 2 : 0;
  if (tile & DX_BLANK && dx_mark == DX_TINT && face <= DX_LAST) face += 5;      /* as in MAGPIEdx, a tile being placed keeps its player's color */
  face_(p, pitch, z, 0, face, ring);
  letter(p, pitch, z, tile, face, 0, ring);
}
/* how much of a shadow blurred by 2 is at each pixel from 3 outside an edge to 3 inside, of 255 */
static const u8 blur[7] = {2, 17, 79, 176, 238, 253, 255};
static int near_(int x, int w) { int e = x < w - 1 - x ? x : w - 1 - x; return e < -3 ? 0 : blur[e > 3 ? 6 : e + 3]; }
static u8 shadow(const DxSize *z, int x, int y, int around) {
  int i, j, a, s = 0; for (j = -1, y--; j < 2; j++) for (i = -1; i < 2; i++, around >>= 1) if (around & 1 && (a = near_(x - i * z->pitch, z->sq)) != 0) s += a * near_(y - j * z->pitch, z->sq);
  s = (s * 15 + 32768) >> 16; return ramp(R_SHADE, 0)[s > 15 ? 15 : s];
}
void dx_gap(u8 *p, int pitch, const DxSize *z, int around) {
  int i, n = z->sq; u8 *q = p - pitch - 1, *e = p + n * pitch - 1, t = DX_GROUND, u = t, l = t, r = t; if (!UP) around = 0;
#define SAME (!around || (i > 5 && i < n - 4))  /* along the middle of a side nothing changes */
  for (i = -1; i <= n; i++) { if (!SAME) { t = shadow(z, i, -1, around); u = shadow(z, i, n, around); } *q++ = t; *e++ = u; }
  for (i = 0; i < n; i++, p += pitch) { if (!SAME) { l = shadow(z, -1, i, around); r = shadow(z, n, i, around); } p[-1] = l; p[n] = r; }
}
void dx_coords(u8 *p, int pitch, const DxSize *z) {
  int i; for (i = 0; i < 15; i++) { shape(p + i * z->pitch, pitch, z->crd + i, ramps(R_GMUTED, 0), flat); shape(p + i * z->pitch * pitch, pitch, z->crd + 15 + i, ramps(R_GMUTED, 0), flat); }
}
/* one of them: 0 to 14 above the board, p its column's first square; 15 to 29 beside it, p its row's */
void dx_coord(u8 *p, int pitch, const DxSize *z, int i) { shape(p, pitch, z->crd + i, ramps(R_GMUTED, 0), flat); }
/* the rack's shadows, 2 pixels beside a tile and as many below as its place has, added to those that are there */
static void add(u8 *q, int x, int y, int w, int h) {
  const u8 *r = ramp(R_SHADE, 0); int c = y < 3 || y > h - 3 ? 2 : 0, s = (near_(x - c, w - 2 * c) * near_(y - 1, h) * 15 + 32768) >> 16, i = 0;   /* less at the round corners */
  if (!s) return;
  while (i < 14 && r[i] != *q) i++;
  if (r[i] == *q) *q = r[i + s > 15 ? 15 : i + s];
}
static void rack(u8 *p, int pitch, const DxSize *z, int tile, int flags) {
  int face = flags & DX_MARKED ? DX_LAST : DX_TILE, r = z->held, x, y, w = z->rw, h = z->rh, e = r < 3 ? r : 3;
  if (tile == DX_NONE) return;
  if (flags & DX_HELD) { p -= z->rise * pitch; box(p - r * (pitch + 1), pitch, w + 2 * r, h + 2 * r, z->cheld, ramp(R_GACC, 0), 0, 0); box(p, pitch, w, h, z->crack, ramp(R_ACCFACE, face), ramps(R_INK, face), bands(z, 1)); }
  else {
    face_(p, pitch, z, 1, face, flags & DX_TARGET ? 2 : 0);
    if (UP) { for (y = 0; y < h; y++) for (x = 1; x <= 2; x++) { add(p + y * pitch - x, -x, y, w, h); add(p + y * pitch + w - 1 + x, w - 1 + x, y, w, h); } for (; y < h + e; y++) for (x = -2; x < w + 2; x++) add(p + y * pitch + x, x, y, w, h); }
  }
  rackletter(p, pitch, z, tile, face, 0);
}
static void clear(u8 *p, int pitch, int w, int h) { while (h--) { memset(p, DX_GROUND, w); p += pitch; } }
void dx_rack(u8 *p, int pitch, const DxSize *z, int tile, int flags) {
  int r = z->held; clear(p - (r + z->rise) * pitch - r, pitch, z->rw + 2 * r, z->rh + 2 * r + z->rise); rack(p, pitch, z, tile, flags);
}
void dx_rack_row(u8 *p, int pitch, const DxSize *z, int step, const u8 tile[7], int held, int marked) {
  int r = z->held, i; clear(p - (r + z->rise) * pitch - r, pitch, 6 * step + z->rw + 2 * r, z->rh + 2 * r + z->rise);
  for (i = 0; i < 7; i++) if (i != held) rack(p + i * step, pitch, z, tile[i], marked >> i & 1 ? DX_MARKED : 0);
  if (held >= 0) rack(p + held * step, pitch, z, tile[held], DX_HELD | (marked >> held & 1 ? DX_MARKED : 0));
}
void dx_caret(u8 *p, int pitch, const DxSize *z, int step, int i) {
  int y; p += i * step - ((step - z->rw + 1) >> 1) - 1; for (y = 0; y < z->rh; y++, p += pitch) p[0] = p[1] = p[2] = DX_ACCENT;
}

const u8 *dx_colors(int light) { light = light != 0; ramp_ = dx_ramp[light]; tiles_ = dx_face[light]; return dx_dac[light]; }
/* the soft shadow: what each color becomes with 0 to 9 parts in 32 of black over it, as near as the palette has it; a wrong tint is worse than a wrong depth */
#define DEEP 9
static u8 shade[DEEP + 1][256];
void dx_shades(const u8 *dac) {
  int k, i, j; for (k = 0; k <= DEEP; k++) for (i = 0; i < 256; i++) {
    const u8 *q = dac + 3 * DX_FIRST; int f = 32 - k, r = dac[3 * i] * f, g = dac[3 * i + 1] * f, b = dac[3 * i + 2] * f, best = 0x7FFFFFFF, d;
    shade[k][i] = (u8)i; if (k) for (j = DX_FIRST; j < DX_FIRST + DX_COUNT; j++, q += 3) { int u = 32 * q[0] - r, v = 32 * q[1] - g, w = 32 * q[2] - b; d = u * u + v * v + w * w + 2 * ((u - v) * (u - v) + (v - w) * (v - w)); if (d < best) { best = d; shade[k][i] = (u8)j; } }
  }
}
void dx_drag_box(const DxSize *z, int x, int y, int rk, int *bx, int *by, int *bw, int *bh) {
  int s = z->soft; *bx = x - s; *by = y + z->drop - s; *bw = (rk ? z->rw : z->sq) + 2 * s; *bh = (rk ? z->rh : z->sq) + 2 * s;
}
/* 35% black, blurred by 16 and 6 lower (of a tile of 38): between two depths the pixels are mixed in a pattern of 4 x 4 */
static int soft(const u8 *t, int s, int x, int w) { int a = x + s, b = w - 1 - x + s, u = a >= 2 * s ? 255 : t[a], v = b >= 2 * s ? 255 : t[b]; return u + v > 255 ? u + v - 255 : 0; }
void dx_drag(u8 *s, int pitch, int sw, int sh, const DxSize *z, int x, int y, int tile, int face, int rk, int ok) {
  static const u8 mix[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  static u8 t[64 * 64], across[128]; int w = rk ? z->rw : z->sq, h = rk ? z->rh : z->sq, d = z->soft, i, j, n, v; u8 *q; const DxShape *c = &dx_shape[rk ? z->crack : z->ctile][1]; const u8 *b = dx_bits + c->at, *band = bands(z, rk), *tab = dx_rows + z->softat; Ramps in;
  if (!ok) face = 4;
  for (i = -d; i < w + d; i++) across[i + d] = (u8)soft(tab, d, i, w);
  for (j = -d; j < h + d; j++) {
    int yy = y + z->drop + j, a = x - d, f = x + w + d, g = soft(tab, d, j, h) * 179; if (yy < 0 || yy >= sh) continue;
    if (a < 0) a = 0;
    if (f > sw) f = sw;
    for (i = a, q = s + yy * pitch; i < f; i++) { v = (int)((unsigned)(across[i - x + d] * g) >> 16) + mix[yy & 3][i & 3]; v >>= 4; if (v) q[i] = shade[v > DEEP ? DEEP : v][q[i]]; }
  }
  /* the tile, with corners in one bit: what lies behind them can be anything */
  in = ramps(R_INK, face); for (j = 0, q = t; j < h; j++, q += 64) memset(q, in[band[j]][0], w);
  if (UP) {                                     /* its edge and foot */
    int m = z->n[rk], f = z->foot[rk]; const u8 *e = tiles_ + z->face[rk] + 2 * face * h * (m + 1) + m;
    memset(t, e[0], w); for (j = h - f; j < h; j++) memset(t + 64 * j, e[j * (m + 1)], w);
  }
  if (rk) rackletter(t, 64, z, tile, face, 1); else letter(t, 64, z, tile, face, 1, 0);
  for (j = 0, q = t; j < h; j++, q += 64) {
    int k = j < c->h ? j : h - 1 - j < c->h ? h - 1 - j : -1, a, f; n = 0;
    if (y + j < 0 || y + j >= sh) continue;
    if (k >= 0) while (n < c->w && !(b[k] << n & 0x80)) n++;
    a = x + n; f = x + w - n; if (a < 0) a = 0; if (f > sw) f = sw; i = f - a; if (i > 0) memcpy(s + (y + j) * pitch + a, q + a - x, i);
  }
}
