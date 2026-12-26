/* Tiles and rack as models, drawn by the PlayStation's drawing chip over the flat picture of video_psx.c. After t3.c of the Nintendo 64 version, whose look this is, in whole numbers: the processor has no floating point, and
   the chip takes corners in whole dots only.
   Places are those of the 600 x 440 picture, with z toward the eye, one unit a pixel. The camera hangs over the board and somewhat toward the player, with its film parallel to the board ("shift lens"): so the board's
   plane stays as it is drawn flat, dot for dot, a tile's face is moved but not turned or squeezed, and its front side shows. The rack is looked at the same way from over its upper edge; its plane is the sloping back.
   Painter's order. What is drawn: every rectangle of the flat picture that was drawn anew, with all that stands in it. See DESIGN.md, Models */
#include <string.h>
#include "hw.h"
#include "app.h"
#include "../screen/vid.h"
#include "../dxtiles/dxtiles.h"
#include "t3.h"
#include "pad.h"
#include "rackdat.h"
void vid_flush(void); void g_mark(s16 x, s16 y, s16 w, s16 h);
#define DZ (&dx_size[0])
#define L vid.l
#define TALL 9                  /* a tile's height on the board, dots */
#define RTALL 11                /* and on the rack, where it is larger */
#define FALL 17                 /* of 256: how much a face loses from left to right, and again from top to bottom */
#define SHADOW 88               /* of 128: the darkest a tile's shadow gets */
#define BCX 407                 /* the board's camera, x and y in halves, and how high */
#define BCY 2207
#define BCD 1300
#define RCX 406
#define RCY 238                 /* 119 */
#define RCD 600
/* ---- what there is ---- */
static struct { u8 tile, kind, away; } cell[240]; static struct { u8 tile, flags, away; } place_[7];      /* 255: no tile. away: it is still on its way there */ static u8 signs_, rackon;
/* ---- commands for the chip: a linked list in two halves, one is written while the other is drawn ---- */
#define NCMD 4096
static u32 *cmd, *cp, *half, *last_; u32 t3_words, t3_us; static u32 words_; u8 steady_; static u32 tp_;
static s16 beam0, beam1; static u8 waits_;
static void go(void) { if (cp == half) return; if (waits_) { waits_ = 0; gpu_latch(half, vid_line(beam1)); } else gpu_list(half); half = cp = half == cmd ? cmd + NCMD : cmd; last_ = 0; }
static u32 *node(u8 n) { u32 *p; if (cp + n + 1 > half + NCMD) go(); p = cp; cp += n + 1; *p = (u32)n << 24 | 0xFFFFFF; if (last_) *last_ = (*last_ & 0xFF000000) | ((u32)p & 0xFFFFFF); last_ = p; words_ += n; return p + 1; }
u8 *t3_scratch(void) { gpu_wait(); return (u8 *)cmd; }
#define XY(x, y) ((u32)(u16)(y) << 16 | (u16)(x))
#define RGB_(r, g, b) ((u32)(b) << 16 | (u32)(g) << 8 | (r))
/* the page of texture, with how the colors of semi-transparent pieces go together: 0 half and half, 1 added, 2 taken away */
#define P4 0
#define P8 0x80
#define P15 0x100
static void page(u32 p) { if (p == tp_) return; tp_ = p; *node(1) = 0xE1000600 | p; }           /* mixed dots for light that changes; lines of both halves are drawn at any time */
#define MIX(m) page((m) << 5)
static void one_(u32 c) { *node(1) = c; }
static void bar(s16 x, s16 y, s16 w, s16 h, u32 c) { u32 *p; if (w <= 0 || h <= 0) return; p = node(3); p[0] = 0x60000000 | c; p[1] = XY(x, y); p[2] = XY(w, h); }
#define SEMI 0x02000000
static void flat4(s16 x0, s16 x1, s16 y0, s16 x2, s16 x3, s16 y1, u32 c) { u32 *p = node(5); p[0] = 0x28000000 | c; p[1] = XY(x0, y0); p[2] = XY(x1, y0); p[3] = XY(x2, y1); p[4] = XY(x3, y1); }
/* ---- light. 256: 1 ---- */
typedef struct { u8 r, g, b; } Rgb;
static Rgb rgb16(u16 c) { Rgb o; o.r = (c & 31) << 3; o.g = (c >> 5 & 31) << 3; o.b = (c >> 10 & 31) << 3; o.r |= o.r >> 5; o.g |= o.g >> 5; o.b |= o.b >> 5; return o; }
static s32 light_(s32 x, s32 y, s32 z) { s32 d = (x * -1720 + y * -2130 + z * 3047) >> 12; if (d < 0) d = d * 90 >> 8; return (2048 + (d * 2753 >> 12)) >> 4; }      /* of a direction, 4096 long */
static u32 lit_(const Rgb *c, s32 l) { s32 r = c->r * l >> 8, g = c->g * l >> 8, b = c->b * l >> 8; if (l < 256) { g = g * (256 - ((256 - l) * 36 >> 8)) >> 8; b = b * (256 - ((256 - l) * 77 >> 8)) >> 8; }       /* what is in the shade is warmer: light comes back from the wood */ return RGB_(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b); }
static const s16 edgel[4] = {321, 139, 122, 296}, sidel[4] = {217, 103, 97, 200};       /* the bevels and the sides: above, right, below, left. The sun stands at the upper left */
/* ---- textures: tiles' faces, 48 of 40 x 40 at most in the video memory ---- */
#define NTEX 48
static struct { u16 key, ink; u32 used; } tx[NTEX]; static u32 txuse; u32 t3_faces;
/* a button's sign on the lower left of a tile whose picture is at a, h dots high */
void t3_stamp(u8 *a, u16 st, u8 h, u8 i) { static const u8 which[7] = {12, 10, 11, 13, 2, 0, 1}; const Sign *s = &signs[which[i]]; u8 x, y; for (y = 0; y < 13; y++) for (x = 0; x < 13; x++) if (s->plate[y] << x >> 31) a[(y + h - 15) * st + x + 2] = s->sign[y] << x >> 31 ? s->c : SIGNP; }
static u8 face(u8 tile, u8 kind, u8 rk, u8 sign) { u16 key = tile | (u16)kind << 8 | rk << 11 | (u16)sign << 12; u8 i, k = 0; static u32 t_[56 * 56 / 4], o_[400]; u8 *t = (u8 *)t_, *a = t + 8 * 56 + 8; const DxSize *z = DZ;
  for (i = 0; i < NTEX; i++) { if (tx[i].used && tx[i].key == key) { tx[i].used = ++txuse; return i; } if (tx[i].used < tx[k].used) k = i; }
  if (tx[k].used) go(); gpu_wait(); t3_faces++; tx[k].key = key; tx[k].used = ++txuse; { int w = rk ? z->rw : z->sq, h = rk ? z->rh : z->sq, x, y; u8 o = dx_opt; dx_opt &= ~DX_RAISED; if (rk) dx_rack(a, 56, z, tile, kind == DX_LAST ? DX_MARKED : 0); else dx_tile(a, 56, z, tile, kind, 0); dx_opt = o;
    { u8 g = a[(h >> 1) * 56 + 1]; tx[k].ink = g; for (y = 0; y < h; y++) for (x = 0; x < 6; x++) { u8 *q = a + y * 56; if (x + y < 6 || x + h - 1 - y < 6) q[x] = q[w - 1 - x] = g; } }        /* square corners: the model has its own */
    if (sign) t3_stamp(a, 56, h, sign - 1);
    for (y = 0; y < 40; y++) memcpy((u8 *)o_ + y * 40, a + y * 56, 40); if (steady_) { GP0 = 0xE6000000; gpu_load(o_, 940 + 20 * (k & 3), (k >> 2) * 40 + (k > 23 ? 16 : 0), 20, 40); gpu_wait(); GP0 = 0xE6000001; } else gpu_load(o_, 940 + 20 * (k & 3), (k >> 2) * 40 + (k > 23 ? 16 : 0), 20, 40); } return k; }
#define CLUT(x, y) ((u32)((y) << 6 | (x) >> 4) << 16)
#define FACEP(k) ((u32)(14 | ((k) > 23) << 4 | P8))
#define FACEUV(k, u, v) ((u32)(((k) % 24 >> 2) * 40 + (v)) << 8 | (88 + 40 * ((k) & 3) + (u)))
void t3_colors(void) { u16 i; for (i = 0; i < NTEX; i++) tx[i].used = 0; }
/* ---- a tile that lies square to the picture, as nearly all do ---- */
/* what is the same for all tiles of a kind: of the face's edge, the tile's edge and its foot how far it is moved by the camera (4096: not at all) and half its width and height, in 256ths of a dot */
typedef struct { s32 k[3], hx[3], hy[3]; s16 cx, cy, d; u8 w, h; } Kind; static Kind onboard_, onrack[2];
static void kind_(Kind *o, s16 cx, s16 cy, s16 d, s16 at, u8 w, u8 h, u8 tall) { u8 i; s32 s = ((s32)(d - tall - at) << 16) / d; o->cx = cx; o->cy = cy; o->d = d; o->w = w; o->h = h; for (i = 0; i < 3; i++) { s32 z = at * 256 + ((i == 0 ? tall * 256 : i == 1 ? tall * 256 - 410 : 0) * s >> 16), k = (s32)(((u32)d << 20) / (u32)(d * 256 - z)) , ring = i ? 0 : 512; o->k[i] = k; o->hx[i] = ((w * 128 - ring) * s >> 16) * k >> 12; o->hy[i] = ((h * 128 - ring) * s >> 16) * k >> 12; } }
static u8 shade_;       /* the tile's letter: no two pieces of wood are quite the same */
static u8 hidden_;      /* sides that need not be drawn, for another tile stands there: 1 right, 2 front, 4 left */
#define ROUND8(v) (((v) + 128) >> 8)
static void quadt(s16 x0, s16 y0, s16 x1, s16 y1, u32 c0, u32 c1, u32 c2, u8 k, u8 u, u8 v, u8 w, u8 h) { u32 *p = node(12); u32 pg = FACEP(k); p[0] = 0x3C000000 | c0; p[1] = XY(x0, y0); p[2] = CLUT(PALX, PALY) | FACEUV(k, u, v); p[3] = c1; p[4] = XY(x1, y0); p[5] = pg << 16 | FACEUV(k, u + w, v); p[6] = c1; p[7] = XY(x0, y1); p[8] = FACEUV(k, u, v + h); p[9] = c2; p[10] = XY(x1, y1); p[11] = FACEUV(k, u + w, v + h); tp_ = 0xFFFF; }
static void tile_(const Kind *q, s16 ax, s16 ay, u8 tex) { s16 xl[3], xr[3], yt[3], yb[3]; s32 a[4], dx, dy; u8 i; u16 ink = tx[tex].ink; Rgb col = rgb16(vid_16(ink)), sc; s16 tone = 128 - (ink + shade_ * 5) % 7 * 3 / 4, tb = tone - shade_ % 3; 
  col.r = col.r * tone >> 7; col.g = col.g * tone >> 7; col.b = col.b * tb >> 7; sc.r = col.r * 251 >> 8; sc.g = col.g * 238 >> 8; sc.b = col.b * 215 >> 8;
  for (i = 0; i < 3; i++) { s32 mx = EDGE * 256 + q->cx * 128 + ((ax * 2 - q->cx) * q->k[i] >> 5), my = EDGE * 256 + q->cy * 128 + ((ay * 2 - q->cy) * q->k[i] >> 5); if (!i) { dx = ROUND8(mx - q->hx[0]) * 256 - (mx - q->hx[0]); dy = ROUND8(my - q->hy[0]) * 256 - (my - q->hy[0]); } mx += dx; my += dy; xl[i] = ROUND8(mx - q->hx[i]); xr[i] = ROUND8(mx + q->hx[i]); yt[i] = ROUND8(my - q->hy[i]); yb[i] = ROUND8(my + q->hy[i]); }
  xr[0] = xl[0] + q->w - 4; yb[0] = yt[0] + q->h - 4; xl[1] = xl[0] - 2; xr[1] = xr[0] + 2;        /* whole dots, so that all have the same edges */
  if (!(hidden_ & 2) && yb[2] > yb[1]) { u32 *p, c0 = lit_(&sc, sidel[2] * 287 >> 8), c1 = lit_(&sc, sidel[2] * 184 >> 8); p = node(8); p[0] = 0x38000000 | c0; p[1] = XY(xl[1], yb[1]); p[2] = c0; p[3] = XY(xr[1], yb[1]); p[4] = c1; p[5] = XY(xl[2], yb[2]); p[6] = c1; p[7] = XY(xr[2], yb[2]); }
  if (yt[1] > yt[2]) flat4(xl[2], xr[2], yt[2], xl[1], xr[1], yt[1], lit_(&sc, sidel[0]));
  { s16 y = (yt[1] + yt[2]) >> 1; if (!(hidden_ & 1)) bar(xr[1], y, xr[2] - xr[1], yb[1] - y, lit_(&sc, sidel[1])); if (!(hidden_ & 4)) bar(xl[2], y, xl[1] - xl[2], yb[1] - y, lit_(&sc, sidel[3])); }
  /* the bevels: those at the sides whole, the upper and lower one over their ends */
  bar(xr[0], yt[1], xr[1] - xr[0], yb[1] - yt[1], lit_(&col, edgel[1])); bar(xl[1], yt[1], xl[0] - xl[1], yb[1] - yt[1], lit_(&col, edgel[3])); if (yt[0] > yt[1]) flat4(xl[1], xr[1], yt[1], xl[0], xr[0], yt[0], lit_(&col, edgel[0])); if (yb[1] > yb[0]) flat4(xl[0], xr[0], yb[0], xl[1], xr[1], yb[1], lit_(&col, edgel[2]));
  /* the face, dot for dot */
  { u32 c[3]; for (i = 0; i < 3; i++) { s16 l = 256 - i * FALL; c[i] = RGB_(tone * l >> 8, tone * l >> 8, tb * l >> 8); } quadt(xl[0], yt[0], xr[0], yb[0], c[0], c[1], c[2], tex, 2, 2, q->w - 4, q->h - 4); } }
/* ---- a tile in the air, turned: x, y, z in 16ths of a dot, size and the sines of its small angles 4096: 1 ---- */
typedef struct { s32 x, y, z, size, ax, ay; } Pose;
typedef struct { s32 cx, cy, d; } Cam;          /* 16ths */
typedef struct { s16 x, y; } Vx;
static void see_(Vx *o, const Cam *c, s32 x, s32 y, s32 z) { s32 k = (c->d << 12) / (c->d - z); o->x = EDGE + ((c->cx + ((x - c->cx) * k >> 12) + 8) >> 4); o->y = EDGE + ((c->cy + ((y - c->cy) * k >> 12) + 8) >> 4); }
static s32 area(const Vx *a, const Vx *b, const Vx *c) { return (b->x - a->x) * (c->y - a->y) - (c->x - a->x) * (b->y - a->y); }
static void block(const Cam *c, const Pose *m, u8 w, u8 h, u8 tall, u8 tex) { Vx v[12]; s8 i, side; s32 sa = m->ax, sb = m->ay, ca = 4096 - (sa * sa >> 13), cb = 4096 - (sb * sb >> 13), X, Y, Z, l; Rgb col = rgb16(vid_16(tx[tex].ink)), sc; sc.r = col.r * 251 >> 8; sc.g = col.g * 238 >> 8; sc.b = col.b * 215 >> 8;
#define TURN(x, y, z) { s32 y1 = ((y) * ca - (z) * sa) >> 12, z1 = ((y) * sa + (z) * ca) >> 12; X = ((x) * cb + z1 * sb) >> 12; Y = y1; Z = (z1 * cb - (x) * sb) >> 12; }
  for (i = 0; i < 12; i++) { u8 k = i & 3; s32 ring = i < 4 ? 32 : 0, z = (i < 4 ? tall * 16 : i < 8 ? tall * 16 - 26 : 0) * m->size >> 12, x = (k == 1 || k == 2 ? w * 8 - ring : ring - w * 8) * m->size >> 12, y = (k > 1 ? h * 8 - ring : ring - h * 8) * m->size >> 12; TURN(x, y, z) see_(&v[i], c, m->x + X, m->y + Y, m->z + Z); }
  { static const s8 nx[4] = {0, 1, 0, -1}, ny[4] = {-1, 0, 1, 0}; u32 *p;
    for (side = 0; side < 8; side++) { u8 j = (side + 1) & 3, k = side & 3; const Vx *a = &v[side < 4 ? 4 + j : j], *b = &v[side < 4 ? 4 + k : k], *e = &v[side < 4 ? 8 + k : 4 + k], *d = &v[side < 4 ? 8 + j : 4 + j]; u32 c0, c1; if (area(a, b, e) + area(a, e, d) <= 0) continue;
      if (side < 4) { TURN(nx[k] * 4096, ny[k] * 4096, 0) l = light_(X, Y, Z); c0 = lit_(&sc, l * 287 >> 8); c1 = lit_(&sc, l * 184 >> 8); } else { TURN(nx[k] * 2540, ny[k] * 2540, 3195) l = light_(X, Y, Z) - 256; l = 256 + (l > 0 ? l * 614 >> 8 : l * 410 >> 8); c0 = c1 = lit_(&col, l); }
      p = node(8); p[0] = 0x38000000 | c0; p[1] = XY(a->x, a->y); p[2] = c0; p[3] = XY(b->x, b->y); p[4] = c1; p[5] = XY(d->x, d->y); p[6] = c1; p[7] = XY(e->x, e->y); }
    TURN(0, 0, 4096) l = light_(X, Y, Z); { static const u8 o[4] = {0, 1, 3, 2}; u32 pg = FACEP(tex); p = node(12); for (i = 0; i < 4; i++) { u8 k = o[i]; s32 q = l * (261 - FALL * ((i & 1) + (i >> 1))) >> 9; if (q > 255) q = 255; p[i * 3] = RGB_(q, q, q) | (i ? 0 : 0x3C000000); p[i * 3 + 1] = XY(v[k].x, v[k].y); p[i * 3 + 2] = FACEUV(tex, i & 1 ? w - 2 : 2, i > 1 ? h - 2 : 2) | (i == 0 ? CLUT(PALX, PALY) : i == 1 ? pg << 16 : 0); } tp_ = 0xFFFF; } } }
/* ---- shadows on the board: a square is drawn again darker, in 3 x 3 pieces whose corners have what falls there from the tiles round it (7 of the 3 x 3: the light comes from the upper left) ---- */
static const u8 grid[4] = {0, 3, 10, 25}; static u8 patch[128][16], patchok[128];
static s16 ramp2(s16 d, s16 w) { return d <= -w ? 0 : d >= w ? 256 : 128 + d * 128 / w; }       /* both in quarters of a dot */
static const u8 *shade_of(u8 mask) { u8 k, a, b, x, y; u8 *p = patch[mask]; static s16 f[2][3][4]; static u8 made; if (patchok[mask]) return p; patchok[mask] = 1; if (!made) { made = 1; for (k = 0; k < 2; k++) for (a = 0; a < 3; a++) for (x = 0; x < 4; x++) { s16 o = (a - 1) * 100 + (k ? 6 : 20), w = k ? 10 : 22; f[k][a][x] = ramp2(grid[x] * 4 - o, w) * ramp2(o + 96 - grid[x] * 4, w) >> 8; } }
  for (y = 0; y < 4; y++) for (x = 0; x < 4; x++) { s32 s[2] = {0, 0}; for (k = 0; k < 2; k++) { for (a = 0; a < 3; a++) for (b = 0; b < 3; b++) if (mask >> (a * 3 + b) & 1) s[k] += f[k][b][x] * f[k][a][y] >> 8; if (s[k] > 256) s[k] = 256; } s[0] = (s[0] * 184 + s[1] * 102) >> 8; if (s[0] > 256) s[0] = 256; p[y * 4 + x] = 128 - (s[0] * SHADOW >> 8); } return p; }
static void shaded(s16 x, s16 y, const u8 *g, u8 nx, u8 ny, u8 own) { u8 i, j, k; u16 fx = x, fy = FLATY + y; u32 pg = (10 + (fx >> 7)) | (fy >> 8) << 4 | P8; u8 u = fx & 127, v = fy, gy[4] = {0, 3, 10, 25}; if (v == 231 && ny == 3) { gy[3] = 24; for (i = 0; i < nx; i++) { u32 *p; u8 c = (g[12 + i] + g[13 + i]) >> 1; if (c == 128) continue; page(pg); p = node(4); p[0] = 0x64000000 | RGB_(c, c, c); p[1] = XY(EDGE + x + grid[i], EDGE + y + 24); p[2] = CLUT(PALX, PALY) | 255 << 8 | (u + grid[i]); p[3] = XY(grid[i + 1] - grid[i], 1); } }       /* the page ends with this square: 256 is not a row that a corner can name */
  for (j = 0; j < ny; j++) for (i = 0; i < nx; i++) { const u8 *a = g + j * 4 + i; u32 *p; if ((a[0] & a[1] & a[4] & a[5]) == 128 || (own && i < 2 && j < 2)) continue; p = node(12); for (k = 0; k < 4; k++) { u8 e = i + (k & 1), f = j + (k >> 1), c = g[f * 4 + e]; p[k * 3] = RGB_(c, c, c) | (k ? 0 : 0x3C000000); p[k * 3 + 1] = XY(EDGE + x + grid[e], EDGE + y + gy[f]); p[k * 3 + 2] = (u32)(u8)(v + gy[f]) << 8 | (u8)(u + grid[e]) | (k == 0 ? CLUT(PALX, PALY) : k == 1 ? pg << 16 : 0); } tp_ = 0xFFFF; } }
/* the shadow of one tile by itself, for the rack and for those in the air: taken away from what is there, soft at its edges */
static void cast(s16 x, s16 y, s16 w, s16 h, u32 c) { s16 gx[4], gy[4]; u8 i, j, k; s16 sx = w > 60 ? 10 : w * 9 >> 5, sy = h * 9 >> 5; MIX(2); x += EDGE; y += EDGE; gx[0] = x - sx / 2; gx[1] = x + sx / 2; gx[2] = x + w - sx / 2; gx[3] = x + w + sx / 2; gy[0] = y - sy / 2; gy[1] = y + sy / 2; gy[2] = y + h - sy / 2; gy[3] = y + h + sy / 2;
  for (j = 0; j < 3; j++) for (i = 0; i < 3; i++) { u32 *p = node(8); if ((i ^ j) & 1 || i == 1) for (k = 0; k < 4; k++) { u8 e = i + (k & 1), f = j + (k >> 1); p[k * 2] = (e == 0 || e == 3 || f == 0 || f == 3 ? 0 : c) | (k ? 0 : 0x3A000000); p[k * 2 + 1] = XY(gx[e], gy[f]); }
    else for (k = 0; k < 4; k++) { static const u8 o[4] = {1, 0, 3, 2}; u8 q = i == j ? o[k] : k, e = i + (q & 1), f = j + (q >> 1); p[k * 2] = (e == 0 || e == 3 || f == 0 || f == 3 ? 0 : c) | (k ? 0 : 0x3A000000); p[k * 2 + 1] = XY(gx[e], gy[f]); } } }      /* a corner's two triangles meet along the line from the dark corner outward */
/* ---- the rack: its outline from the side, drawn along its length ---- */
#define RY0 391                 /* its back's upper edge */
#define RY1 444                 /* and the ledge's lower one */
#define RX0 53
#define RX1 353
static void sweep(const s16 (*o)[6], u8 n) { u8 i, k; for (i = 0; i + 1 < n; i++, o += 2) { u32 *p; s16 v0 = o[0][5], v1 = o[2][5]; if (v1 < v0) v0 -= 32; if (v0 < 0) { v0 += 0; } p = node(12); for (k = 0; k < 4; k++) { const s16 *q = o[k]; s16 v = k > 1 ? v1 : v0 < 0 ? 0 : v0; p[k * 3] = RGB_(q[2], q[3], q[4]) | (k ? 0 : 0x3C000000); p[k * 3 + 1] = XY(q[0], q[1]); p[k * 3 + 2] = (u32)(224 + v) << 8 | (k & 1 ? 127 : 0) | (k == 0 ? CLUT(PALX, PALY + 1) : k == 1 ? (u32)(14 | 16 | P4) << 16 : 0); } tp_ = 0xFFFF; } }
static void slot_at(u8 i, u8 up, s16 *x, s16 *y) { *x = L->rx + i * L->rp + L->rw / 2; *y = L->ry + 11 - (up ? 6 : 0); }     /* its middle, on the back */
#define WOODSH RGB_(84, 54, 30)
#define GROUNDSH (vid.light ? RGB_(110, 110, 112) : RGB_(20, 22, 27))
static void rack_(void) { u8 i, h; s16 x, y; if (!rackon) return; cast(RX0 + 36, RY0 + 8, RX1 - RX0 - 62, RY1 - RY0 + 4, GROUNDSH); page(0); sweep(back_, 3); sweep(crest, 7);
  for (i = 0; i < 7; i++) if (place_[i].tile != 255 && !place_[i].away) { slot_at(i, 0, &x, &y); cast(x - L->rw / 2 + 5, y - L->rh / 2 + 7, L->rw + 1, L->rh, WOODSH); }
  for (h = 0; h < 2; h++) for (i = 0; i < 7; i++) { u8 up = place_[i].flags & 1, t; if (place_[i].tile == 255 || place_[i].away || up != h) continue; slot_at(i, up, &x, &y); shade_ = place_[i].tile; t = face(place_[i].tile, place_[i].flags & 2 ? DX_LAST : DX_TILE, 1, signs_ ? i + 1 : 0);
    if (up) { Cam c = {RCX * 8, RCY * 8, RCD * 16}; Vx a, b; Rgb q = rgb16(vid_16(DX_ACCENT)); see_(&a, &c, x * 16 - 344, y * 16 - 352, 112); see_(&b, &c, x * 16 + 344, y * 16 + 352, 112); bar(a.x, a.y, b.x - a.x, b.y - a.y, lit_(&q, 290)); }
    hidden_ = 0; tile_(&onrack[up], x, y, t); }
  page(0); sweep(lip, 8); }
/* ---- the board ---- */
static u8 tiled(s16 r, s16 c) { return r >= 0 && c >= 0 && r < 15 && c < 15 && cell[r << 4 | c].tile != 0 && !cell[r << 4 | c].away; }
/* the squares lie a little deeper than the lines between them: their upper and left edge is in the shade, the lower and right one catches light */
static void sunk(s16 r0, s16 r1, s16 c0, s16 c1) { u8 k; s16 r, c; if (r1 > 14) r1 = 14; if (c1 > 14) c1 = 14; 
  for (k = 0; k < 3; k++) { u32 col; if (k == 0) { MIX(vid.light ? 2 : 0); col = vid.light ? RGB_(62, 62, 64) : 0; } else if (k == 1) { MIX(2); col = vid.light ? RGB_(26, 26, 27) : RGB_(10, 10, 12); } else { MIX(vid.light ? 0 : 1); col = vid.light ? 0xFFFFFF : RGB_(22, 22, 22); } col |= 0x62000000;
    for (r = r0; r <= r1; r++) for (c = c0; c <= c1; c++) { u8 i = r << 4 | c; s16 x, y; u32 *p; if (cell[i].tile && !cell[i].away || i == cur && side == P_HIST) continue; x = EDGE + 16 + c * 25; y = EDGE + 16 + r * 25; p = node(6); p[0] = p[3] = col; if (k < 2) { p[1] = XY(x + k, y + k); p[2] = XY(24 - k, 1); p[4] = XY(x + k, y + k + 1); p[5] = XY(1, 23 - k); } else { p[1] = XY(x + 1, y + 23); p[2] = XY(23, 1); p[4] = XY(x + 23, y + 1); p[5] = XY(1, 22); } } } }
static void board_(const Box *b) { s16 r, c, k, r0 = (b->y0 - 22) / 25 - 1, r1 = (b->y1 - 2) / 25, c0 = (b->x0 - 22) / 25 - 1, c1 = (b->x1 - 10) / 25; if (r0 < 0) r0 = 0; if (c0 < 0) c0 = 0; if (r1 > 15) r1 = 15; if (c1 > 15) c1 = 15;
  for (r = r0; r <= r1; r++) for (c = c0; c <= c1; c++) { u16 m = 0; s8 i, j; for (i = -1; i < 2; i++) for (j = -1; j < 2; j++) if (tiled(r + i, c + j)) m |= 1 << ((i + 1) * 3 + j + 1); m &= 0x7F; if (!(m & 0x1F)) continue; shaded(16 + c * 25, 16 + r * 25, shade_of((u8)m), c == 15 ? 2 : 3, r == 15 ? 2 : 3, (m & 16) != 0); }
  sunk(r0, r1, c0, c1); page(0);
  if (r1 > 14) r1 = 14; for (r = r0; r <= r1; r++) for (k = 0; k < 15; k++) { c = k & 1 ? 14 - (k >> 1) : k >> 1; if (c < c0 || c > c1 || !tiled(r, c)) continue; { u8 i = r << 4 | c, t = face(cell[i].tile, cell[i].kind, 0, 0); shade_ = cell[i].tile; hidden_ = tiled(r, c + 1) | tiled(r + 1, c) << 1 | tiled(r, c - 1) << 2; tile_(&onboard_, 28 + c * 25, 28 + r * 25, t); hidden_ = 0; } } }
/* ---- tiles on their way: from the rack to the board and back, from above for MAGPIE's play and for new tiles, from place to place when the rack is mixed. Nothing waits for them: the game goes on, and they are where they
   belong at once if it wants something else there ---- */
typedef struct { s16 x, y, z; } V3;
typedef struct { u8 on, tile, kind, cell, slot, big; u32 t0; u16 dur; V3 a, b; s16 sa, sb, high; Box was; } Flight; static Flight fl[14]; static u8 quiet; static struct { u8 tile, cell; } gone[7]; static u8 ngone; static u8 drops; static u32 dropt;
#define SMALL 2587              /* 24 / 38: a rack's tile as large as the board's; and the other way */
#define LARGE 6485
static V3 cell_at(u8 i) { V3 p; p.x = 28 + (i & 15) * 25; p.y = 28 + (i >> 4) * 25; p.z = 0; return p; }
static V3 slot3(u8 i) { V3 p; slot_at(i, 0, &p.x, &p.y); p.z = 0; return p; }
#define SLOWLY (side == P_HIST && viewn == 255 && !quiet)
static void land(Flight *f) { if (!f->on) return; f->on = 0; if (f->cell != 255) cell[f->cell].away = 0; if (f->slot != 255) place_[f->slot].away = 0; }
static void cancel(u8 c, u8 sl) { u8 i; for (i = 0; i < 14; i++) if (fl[i].on && ((c != 255 && fl[i].cell == c) || (sl != 255 && fl[i].slot == sl))) land(&fl[i]); }
static Flight *fly(u8 tile, u8 kind, u8 c, u8 sl, V3 a, s16 sa, u16 wait, u16 dur, s16 high, u8 big) { u8 i; Flight *f; for (i = 0; i < 14 && fl[i].on; i++) ; if (i == 14) return 0; f = &fl[i]; f->on = 1; f->tile = tile; f->kind = kind; f->cell = c; f->slot = sl; f->big = big; f->t0 = now_ms() + wait; f->dur = dur; f->high = high; f->a = a; f->sa = sa; f->was.x1 = f->was.x0 = 0; if (c != 255) { f->b = cell_at(c); f->sb = big ? SMALL : 4096; cell[c].away = 1; } else { f->b = slot3(sl); f->sb = big ? 4096 : LARGE; place_[sl].away = 1; } return f; }
static u32 now_;        /* the same for all of one drawing */
/* where it is now: 0 to 4096 of its way */
static void pose(const Flight *f, Pose *p, Cam *c) { s32 t = (s32)(now_ - f->t0), u = t <= 0 ? 0 : t >= f->dur ? 4096 : (t << 12) / f->dur, e = (u * u >> 12) * (3 * 4096 - 2 * u) >> 12, v, w; if (f->cell != 255 && f->a.x == f->b.x && f->a.y == f->b.y) e = u * u >> 12; v = 4096 - e; w = u * (4096 - u) >> 10;
  p->x = (f->a.x * v + f->b.x * e) >> 8; p->y = (f->a.y * v + f->b.y * e) >> 8; p->z = (f->a.z * v + f->b.z * e + f->high * w) >> 8; p->size = (f->sa * v + f->sb * e) >> 12; p->ax = -819 * w >> 12; p->ay = (f->b.x > f->a.x ? 655 : f->b.x < f->a.x ? -655 : 205) * w >> 12; w = (p->y - 380 * 16) * 4096 / 480; w = w < 0 ? 0 : w > 4096 ? 4096 : w;
  c->cx = BCX * 8 + ((RCX - BCX) * 8 * w >> 12); c->cy = BCY * 8 + ((RCY - BCY) * 8 * w >> 12); c->d = BCD * 16 + ((RCD - BCD) * 16 * (w >> 4) >> 8); }
static void around(const Flight *f, Box *b) { Pose p; Cam c; Vx v; s32 r, s, z, x, y; pose(f, &p, &c); see_(&v, &c, p.x, p.y, p.z); r = ((f->big ? 20 : 13) * p.size >> 12) * c.d / (c.d - p.z) + 10; b->x0 = v.x - EDGE - r; b->x1 = v.x - EDGE + r + 1; b->y0 = v.y - EDGE - r - 3; b->y1 = v.y - EDGE + r + 3; s = (((f->big ? 39 : 25) * p.size >> 12) + 6) * 11 >> 4; z = p.z * 5 / 256 + 3; x = (p.x >> 4) + z; y = (p.y >> 4) + z;
  if (x - s < b->x0) b->x0 = x - s; if (y - s < b->y0) b->y0 = y - s; if (x + s + 2 > b->x1) b->x1 = x + s + 2; if (y + s + 2 > b->y1) b->y1 = y + s + 2; }
static void flights_(const Box *b) { u8 i; for (i = 0; i < 14; i++) if (fl[i].on) { Flight *f = &fl[i]; Pose p; Cam c; Box a; u8 t; s16 s, z, q; if ((s32)(now_ - f->t0) < 0) continue; around(f, &a); if (a.x0 >= b->x1 || a.x1 <= b->x0 || a.y0 >= b->y1 || a.y1 <= b->y0) continue; pose(f, &p, &c); t = face(f->tile, f->kind, f->big, 0);
    s = (f->big ? 39 : 25) * p.size >> 12; z = p.z * 5 / 256 + 2; q = (vid.light ? 116 : 64) * 50 / (50 + (p.z >> 4)); cast((p.x >> 4) - s / 2 + z, (p.y >> 4) - s / 2 + z, s, s, RGB_(q, q, q)); page(0); block(&c, &p, f->big ? 38 : 24, f->big ? 39 : 24, f->big ? RTALL : TALL, t); } }
u8 t3_tick(void) { u8 i, any = 0; u32 t = now_ms(); if (opt.flat) return 0; if (gpu_busy()) { for (i = 0; i < 14; i++) if (fl[i].on) return 1; return 0; } now_ = t; for (i = 0; i < 14; i++) if (fl[i].on) { Flight *f = &fl[i]; Box b; any = 1; if (f->was.x1 > f->was.x0) g_mark(f->was.x0, f->was.y0, f->was.x1 - f->was.x0, f->was.y1 - f->was.y0); around(f, &b); g_mark(b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0); f->was = b; if ((s32)(t - f->t0) >= f->dur) { u8 c = f->cell; land(f); if (c != 255) g_mark(12 + (c & 15) * 25, 7 + (c >> 4) * 25, 40, 47); } } if (any) vid_flush(); return any; }
void t3_set(u8 i, u8 tile, u8 kind) { s16 r = i >> 4, c = i & 15; u8 k, was = cell[i].tile; if (was == tile && cell[i].kind == kind) return; if (was != tile) cancel(i, 255); if (SLOWLY && was != tile) {
    if (!tile && cell[i].kind == DX_PLACED && ngone < 7) { gone[ngone].tile = was & 0x80 ? 0 : was; gone[ngone++].cell = i; }
    else if (!was && kind == DX_PLACED) { for (k = 0; k < np && psq[k] != i; k++) ; if (k < np) fly(tile, DX_TILE, i, 255, slot3(pslot[k]), 4096, 0, 170, 46, 1); }
    else if (!was && kind == DX_LAST) { V3 a = cell_at(i); u32 t = now_ms(); if (t - dropt > 60) drops = 0; dropt = t; a.z = 120; fly(tile, kind, i, 255, a, 4096, drops++ * 55, 210, 0, 0); } }
  cell[i].tile = tile; cell[i].kind = kind; g_mark(12 + c * 25, 7 + r * 25, 40, 47); }
void t3_rack(const u16 *w, u8 held_, u8 marked, u8 chord_) { u8 i, j, was[7], n = 0; for (i = 0; i < 7; i++) was[i] = place_[i].tile;
  for (i = 0; i < 7; i++) if ((u8)w[i] != was[i]) { cancel(255, i); n++; }
  if (SLOWLY && n) for (i = 0; i < 7; i++) { u8 t = (u8)w[i]; if (t == was[i] || t == 255) continue; for (j = 0; j < ngone && gone[j].tile != t; j++) ; if (j < ngone) { V3 a = cell_at(gone[j].cell); gone[j].tile = 254; place_[i].tile = t; fly(t, DX_TILE, 255, i, a, SMALL, 0, 170, 46, 1); continue; }
      for (j = 0; j < 7 && !(was[j] == t && (u8)w[j] != t); j++) ; if (j < 7) { was[j] = 253; fly(t, DX_TILE, 255, i, slot3(j), 4096, 0, 200, i < j ? 26 : 12, 1); } else { V3 a = slot3(i); a.z = 110; a.y -= 1; fly(t, DX_TILE, 255, i, a, 4096, i * 45, 220, 0, 1); } }
  ngone = 0; for (i = 0; i < 7; i++) { place_[i].tile = (u8)w[i]; place_[i].flags = (held_ == i) | (marked >> i & 1) << 1; } signs_ = chord_; if (side != P_TITLE) quiet = 0; g_mark(RX0 - 8, RY0 - 6, RX1 - RX0 + 16, L->h - RY0 + 6); }
void t3_clear(void) { u8 i; for (i = 0; i < 14; i++) fl[i].on = 0; memset(cell, 0, sizeof cell); for (i = 0; i < 7; i++) { place_[i].tile = 255; place_[i].away = 0; } ngone = 0; quiet = 1; }
void t3_show_rack(u8 on) { if (on && !rackon) quiet = 0; rackon = on; }
/* ---- all of it, where the flat picture is new ---- */
/* the rooms it needs, taken once and before the words; the wood: 128 x 32 dots of 16 shades */
void t3_init(void) { static const s8 way[32] = {0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 2, 1, 1, 1, 0, 0, 0, 0, -1, -1, -1, -1, -1, -1, -1, 0, 0, 0, 0, 0, 0}; u16 x, y; u32 r = 12345; u8 *p; u16 *q; cmd = half = cp = room(NCMD * 8); p = (u8 *)cmd; memset(p, 0, 2048);
  for (y = 0; y < 32; y++) for (x = 0; x < 128; x++) { u32 g = ((y + way[x >> 2]) & 31) * 2654435761u; u8 t = g >> 27, v; r = r * 1103515245 + 12345; v = 255 - 64 * t / 31 - (t > 27 ? 24 : 0) - ((r >> 24 & 7) + (r >> 20 & 7)) / 2; v = (v - 160) / 6; if (v > 15) v = 15; p[y * 64 + (x >> 1)] |= v << (x & 1 ? 4 : 0); }
  gpu_load(p, WOODX, WOODY, 32, 32); q = (u16 *)(p + 2048); for (x = 0; x < 16; x++) { u8 v = (160 + x * 6) >> 3; q[x] = v | v << 5 | v << 10; } gpu_load(q, PALX, PALY + 1, 16, 1); gpu_wait();
  kind_(&onboard_, BCX, BCY, BCD, 0, 24, 24, TALL); kind_(&onrack[0], RCX, RCY, RCD, 0, 38, 39, RTALL); kind_(&onrack[1], RCX, RCY, RCD, 7, 38, 39, RTALL); }
/* the flat picture, a rectangle of it: pieces of 128 dots at most, that no page of texture ends in */
static void copy(const Box *b) { s16 x, y, x1, y1; for (y = b->y0; y < b->y1; y = y1) { y1 = y < 256 - FLATY && b->y1 > 256 - FLATY ? 256 - FLATY : b->y1; for (x = b->x0; x < b->x1; x = x1) { u32 *p; x1 = (x | 127) + 1; if (x1 > b->x1) x1 = b->x1; page((10 + (x >> 7)) | (y + FLATY) >> 8 << 4 | P8); p = node(4); p[0] = 0x65808080; p[1] = XY(EDGE + x, EDGE + y); p[2] = CLUT(PALX, PALY) | (u32)(u8)(y + FLATY) << 8 | (x & 127); p[3] = XY(x1 - x, y1 - y); } } }
static u32 color(u8 i) { Rgb c = rgb16(vid_16(i)); return RGB_(c.r, c.g, c.b); }
/* the picture's edges beside a rectangle: the colors there go on */
static void edges(const Box *b) { s16 y, e, w = 600, h = 440, x0 = b->x0 ? b->x0 + EDGE : 0, x1 = b->x1 == w ? FBW : b->x1 + EDGE; u8 left = b->x0 < SIDE; const u8 *c = vid_ram + PANELW - 1; if (b->x0 && b->x1 != w && b->y0 && b->y1 != h) return;
  if (!b->x0) bar(0, EDGE + b->y0, EDGE, b->y1 - b->y0, color(DX_GROUND)); if (b->x1 == w) for (y = b->y0; y < b->y1; y = e) { for (e = y + 1; e < b->y1 && c[e * PANELW] == c[y * PANELW]; e++) ; bar(EDGE + w, EDGE + y, EDGE, e - y, color(c[y * PANELW])); }
  if (!b->y0) bar(x0, 0, x1 - x0, EDGE, color(left ? DX_GROUND : c[0])); if (b->y1 == h) bar(x0, EDGE + h, x1 - x0, EDGE, color(left ? DX_GROUND : c[(h - 1) * PANELW])); }
/* what is drawn from here on goes no farther than this, dots of the picture; at: how far down in the video memory */
static void clip(s16 x0, s16 y0, s16 x1, s16 y1, s16 at) { u32 *p = node(3); p[0] = 0xE3000000 | (u32)(y0 + at) << 10 | x0; p[1] = 0xE4000000 | (u32)(y1 + at - 1) << 10 | (x1 - 1); p[2] = 0xE5000000 | (u32)(at & 0x7FF) << 11; }
/* the lines y0 to y1 of the picture, as they lie at 256 on, two and two into one line of the one that is shown */
static void squash(s16 x0, s16 y0, s16 x1, s16 y1, s16 top) { s16 x, e, y, f; u8 k; clip(0, 0, FBW, 240, 0); for (y = y0; y < y1; y = f) { f = y + 128; if (f > y1) f = y1; for (x = x0; x < x1; x = e) { e = (x | 127) + 1; if (e > x1) e = x1; for (k = 0; k < 2; k++) { u32 *p = node(9), pg = (x >> 7) * 2 | 16 | P15, v = y - top + k; u8 u = x & 127, u1 = u + e - x; p[0] = k ? 0x2F000000 : 0x2D000000; p[1] = XY(x, y >> 1); p[2] = v << 8 | u; p[3] = XY(e, y >> 1); p[4] = pg << 16 | v << 8 | u1; p[5] = XY(x, f >> 1); p[6] = (v + f - y) << 8 | u; p[7] = XY(e, f >> 1); p[8] = (v + f - y) << 8 | u1; } } } tp_ = 0xFFFF; }
/* n rectangles that do not overlap */
void t3_picture(const Box *a, u8 n, s16 lo, s16 hi) { u8 i, h; u32 t = now_us(); if (!n) return; beam0 = lo; beam1 = hi; waits_ = !steady_ && hi > lo; words_ = 0; tp_ = 0xFFFF; one_(0x01000000); page(0); one_(steady_ ? 0xE6000001 : 0xE6000000);
  for (h = 0; h <= steady_; h++) for (i = 0; i < n; i++) { Box b = a[i], c; s16 top = steady_ ? h * 240 : 0, end = steady_ ? top + 240 : FBH, at = steady_ ? 256 - top : 0; c.x0 = b.x0 ? b.x0 + EDGE : 0; c.x1 = b.x1 == 600 ? FBW : b.x1 + EDGE; c.y0 = b.y0 ? b.y0 + EDGE : 0; c.y1 = b.y1 == 440 ? FBH : b.y1 + EDGE; if (c.y0 < top) c.y0 = top; if (c.y1 > end) c.y1 = end; if (c.y0 >= c.y1) continue;
      clip(c.x0, c.y0, c.x1, c.y1, at); edges(&b); copy(&b); if (!opt.flat && b.x0 < SIDE) { if (b.y0 < 16 + 15 * 25 + 12) board_(&b); if (b.y1 > RY0 - 6) rack_(); flights_(&b); } if (steady_) squash(c.x0, c.y0, c.x1, c.y1, top); }
  if (steady_) one_(0xE6000000);        /* it would also set the 16th bit of all that is loaded into the video memory after this */
  go(); t3_us = now_us() - t; t3_words = words_; }
