/* Tiles and rack as models, drawn by the console's drawing chip (RDP) over the flat picture of video_n64.c. The processor moves the corners, lights the faces and writes the triangles itself: there is no program in
   the RSP. The triangles' numbers are worked out as in libdragon's rdpq_tri.c (Unlicense).
   Places are those of the 600 x 440 picture, with z toward the eye, one unit a pixel. The camera hangs over the board and somewhat toward the player, with its film parallel to the board ("shift lens"): so the board's
   plane stays as it is drawn flat, dot for dot, a tile's face is moved but not turned or squeezed, and its front side shows. The rack is looked at the same way from over its upper edge; its plane is the sloping back.
   Painter's order, no depth buffer. What is drawn: every rectangle of the flat picture that was drawn anew (t3_under), with all that stands in it. See DESIGN.md, Models */
#include <string.h>
#include "hw.h"
#include "app.h"
#include "../screen/vid.h"
#include "../dxtiles/dxtiles.h"
#include "t3.h"
void vid_flush(void); void g_mark(s16 x, s16 y, s16 w, s16 h);
#define DZ (&dx_size[0])
#define L vid.l
typedef struct { float x, y, z; } V3;
typedef struct { float cx, cy, d; } Cam;
#ifndef CAMK
#define CAMK 900                /* how far below the board's middle the eye is, */
#define CAMD 1300                /* and how high */
#endif
/* how much light and shadow there is. 1: gentle, 2: strong. Percent, but for dots where it says so */
#ifndef DEPTH
#define DEPTH 2
#endif
#if DEPTH == 1
#define TALL 8                  /* a tile's height on the board, dots */
#define RTALL 10                /* and on the rack, where it is larger */
#define FALL .035f              /* how much a face loses from left to right, and again from top to bottom */
#define EDGY 1.25f              /* the bevels: how much farther from the face's light than the light alone would have them */
#define SHADOW 128              /* of 255: the darkest a tile's shadow gets */
#define SINK1 (vid.light ? 48 : 70)                /* of 255: the squares' upper and left edge, first dot */
#define SINK2 (vid.light ? 18 : 28)                /* second dot */
#define RIM (vid.light ? 90 : 14)       /* and their lower and right edge, lighter */
#define GRAIN 44
#define GLEAM .2f
#define ROUND 1.35f            /* the same for the rack's round edges */
#else
#define TALL 9
#define RTALL 11
#define FALL .065f
#define EDGY 1.6f
#define SHADOW 176
#define SINK1 (vid.light ? 72 : 110)
#define SINK2 (vid.light ? 30 : 52)
#define RIM (vid.light ? 150 : 24)
#define GRAIN 64
#define ROUND 1.7f
#define GLEAM .45f
#endif
static Cam bcam = {203.5f, 203.5f + CAMK, CAMD}, rcam;
/* ---- what there is ---- */
static struct { u8 tile, kind, away; } cell[240]; static struct { u8 tile, flags, away; } place_[7];      /* 255: no tile. away: it is still on its way there */ static u8 signs_, rackon;
/* ---- commands for the chip ---- */
#define NCMD 3072
static u64 *cmd, *cp; static u32 stat_px, stat_tri; u32 t3_px, t3_tris, t3_cpu;
static void go(void) { static u8 which; if (cp == cmd) return; *cp++ = 0x29ULL << 56; rdp_run(cmd, cp); cmd = cp = which ? cmd - NCMD : cmd + NCMD; which ^= 1; }      /* two halves: one is written while the other is drawn */
static inline void want(int n) { if (cp + n + 2 > cmd + NCMD) go(); }
/* the lines of the cache that n words will fill: made without reading them from memory first */
static inline void fresh_(int n) { u32 a = ((u32)cp + 15) & ~15u, e = (u32)(cp + n); for (; a < e; a += 16) __asm__ volatile("cache 0x0D, 0(%0)" : : "r"(a)); }
#define PUT(v) (*cp++ = (v))
#define SYNC PUT(0x27ULL << 56);
/* the chip's modes */
#define ONE_ 0x2FULL << 56 | 0ULL << 52 | 3ULL << 38 | 3ULL << 36
#define M_BLEND 0x00500000ULL
#define M_SOFT (M_BLEND | 1 << 14 | 1 << 6 | 1 << 3 | 1 << 13 | 1 << 12 | 2 << 8)         /* edges by how much of a dot they cover */
#define M_FLAT (M_BLEND | 2 << 8)
#define M_ALPHA (M_BLEND | 1 << 14 | 1 << 6 | 2 << 8)
#define CC(a, b, c, d) ((u64)(a) << 52 | (u64)(b) << 28 | (u64)(c) << 47 | (u64)(d) << 15 | (u64)(a) << 37 | (u64)(b) << 24 | (u64)(c) << 32 | (u64)(d) << 6)
#define CA(a, b, c, d) ((u64)(a) << 44 | (u64)(b) << 12 | (u64)(c) << 41 | (u64)(d) << 9 | (u64)(a) << 21 | (u64)(b) << 3 | (u64)(c) << 18 | (u64)(d))
#define C_SHADE (0x3CULL << 56 | CC(8, 8, 16, 4) | CA(7, 7, 7, 6))          /* the shade alone */
#define C_TEX (0x3CULL << 56 | CC(1, 8, 4, 7) | CA(7, 7, 7, 6))             /* texture times shade */
#define C_PLAIN (0x3CULL << 56 | CC(8, 8, 16, 3) | CA(7, 7, 7, 6))          /* the primitive color alone */
#define C_FACE (0x3CULL << 56 | CC(8, 8, 16, 1) | CA(7, 7, 7, 6))           /* the texture alone */
#define C_VEIL (0x3CULL << 56 | CC(8, 8, 16, 3) | CA(7, 7, 7, 3))           /* the primitive color, as much as its alpha */
#define C_DARK (0x3CULL << 56 | CC(8, 8, 16, 7) | CA(1, 7, 3, 7))           /* black, as much as texture times the primitive color's alpha */
#define DITHER ~(3ULL << 38)      /* light that changes over a face would come in steps of 1/32: the chip mixes neighbours in a fixed pattern */
static u8 soft; static u8 mode_; enum { MO_NONE, MO_SHADE, MO_TEX, MO_TEXB, MO_DARK, MO_WOOD, MO_PLAIN, MO_FACE, MO_COPY, MO_LIT, MO_VEIL };
static void mode(u8 m) { u64 a = ONE_, b, c; if ((m | soft << 7) == mode_) return; mode_ = m | soft << 7; want(4); b = soft ? M_SOFT : M_FLAT; c = C_SHADE; switch (m) { case MO_SHADE: a &= DITHER; break; case MO_LIT: a |= 2ULL << 46 | 5ULL << 41; a &= DITHER; c = C_TEX; break; case MO_VEIL: b = M_ALPHA; c = C_VEIL; break; case MO_PLAIN: c = C_PLAIN; break; case MO_FACE: a |= 2ULL << 46 | 5ULL << 41; c = C_FACE; break; case MO_COPY: a |= 2ULL << 52 | 2ULL << 46 | 5ULL << 41; b = 0; break; case MO_TEX: a |= 1ULL << 51 | 2ULL << 46 | 5ULL << 41; c = C_TEX; break; case MO_TEXB: a |= 1ULL << 51 | 2ULL << 46 | 2ULL << 44 | 5ULL << 41; a &= DITHER; c = C_TEX; break; case MO_WOOD: a |= 1ULL << 51 | 2ULL << 44 | 5ULL << 41; a &= DITHER; c = C_TEX; break; case MO_DARK: a |= 2ULL << 44 | 5ULL << 41; b = M_ALPHA; c = C_DARK; } SYNC PUT(a | b); PUT(c); }
/* ---- a triangle ---- */
typedef struct { float x, y, w, r, g, b, s, t; } Vx;    /* w: 1 / depth; s, t in texels */
static inline s32 fix(float f) { if (f > 32767.f) f = 32767.f; if (f < -32767.f) f = -32767.f; return (s32)(f * 65536.f); }      /* the conversion of a number out of range is an exception, and the compiler may do it before the test */
#define HI2(a, b) ((u32)((a) & 0xFFFF0000) | ((u32)(b) >> 16))
#define LO2(a, b) ((u32)(a) << 16 | ((b) & 0xFFFF))
#define W64(a, b) PUT((u64)(u32)(a) << 32 | (u32)(b))
static inline float flo(float f) { s32 i = (s32)f; return (float)(i > f ? i - 1 : i); }
#define SHADED 4
#define TEXED 2
#define DEEP_ 1                 /* the texture runs away from the eye: divided by depth at each dot */
static void tri(const Vx *a, const Vx *b, const Vx *c, u8 how) { const Vx *t; float x1, x2, x3, y1, y2, y3, hx, hy, mx, my, lx, ly, nz, k, ish, ism, isl, fy; s32 f1, f2, f3;
  if (b->y < a->y) { t = a; a = b; b = t; } if (c->y < b->y) { t = b; b = c; c = t; if (b->y < a->y) { t = a; a = b; b = t; } }
  f1 = (s32)flo(a->y * 4); f2 = (s32)flo(b->y * 4); f3 = (s32)flo(c->y * 4); if (f1 == f3) return; x1 = a->x; x2 = b->x; x3 = c->x; y1 = f1 * .25f; y2 = f2 * .25f; y3 = f3 * .25f; hx = x3 - x1; hy = y3 - y1; mx = x2 - x1; my = y2 - y1; nz = hx * my - hy * mx; if (nz < .02f && nz > -.02f) return; ish = hx == 0 ? 0 : hx / hy; ism = my != 0 && mx != 0 ? mx / my : 0; isl = 0; if (f3 != f2) { lx = x3 - x2; ly = y3 - y2; if (lx != 0) isl = lx / ly; } fy = flo(y1) - y1;
  want(24); fresh_(4 + (how & SHADED ? 8 : 0) + (how & TEXED ? 8 : 0)); stat_tri++; stat_px += (u32)((nz < 0 ? -nz : nz) * .5f);
  W64((u32)(0x08 | (how & 6)) << 24 | (u32)(nz < 0) << 23 | (f3 & 0x3FFF), (f2 & 0x3FFF) << 16 | (f1 & 0x3FFF)); W64(fix(x2), fix(isl)); W64(fix(x1 + fy * ish), fix(ish)); W64(fix(x1 + fy * ism), fix(ism)); if (!(how & 6)) return; k = -1.f / nz;
#define GRAD(v1, v2, v3, dx, de, dy, st) float m##dx = v2 - v1, h##dx = v3 - v1, dx = (hy * m##dx - my * h##dx) * k, dy = (mx * h##dx - hx * m##dx) * k, de = dy + dx * ish, st = v1 + fy * de;
  if (how & SHADED) { GRAD(a->r, b->r, c->r, rx, re, ry, r0) GRAD(a->g, b->g, c->g, gx, ge, gy, g0) GRAD(a->b, b->b, c->b, bx, be, by, b0) s32 R = fix(r0), G_ = fix(g0), B = fix(b0), Rx = fix(rx), Gx = fix(gx), Bx = fix(bx), Re = fix(re), Ge = fix(ge), Be = fix(be), Ry = fix(ry), Gy = fix(gy), By = fix(by); const s32 A = 255 << 16;
    W64(HI2(R, G_), HI2(B, A)); W64(HI2(Rx, Gx), HI2(Bx, 0)); W64(LO2(R, G_), LO2(B, A)); W64(LO2(Rx, Gx), LO2(Bx, 0)); W64(HI2(Re, Ge), HI2(Be, 0)); W64(HI2(Ry, Gy), HI2(By, 0)); W64(LO2(Re, Ge), LO2(Be, 0)); W64(LO2(Ry, Gy), LO2(By, 0)); }
  if (how & DEEP_) { float m = a->w > b->w ? a->w : b->w, w1, w2, w3, s1, s2, s3, t1, t2, t3; if (c->w > m) m = c->w; m = 1.f / m; w1 = a->w * m; w2 = b->w * m; w3 = c->w * m; s1 = a->s * 32 * w1; t1 = a->t * 32 * w1; s2 = b->s * 32 * w2; t2 = b->t * 32 * w2; s3 = c->s * 32 * w3; t3 = c->t * 32 * w3; w1 *= 32767; w2 *= 32767; w3 *= 32767;
    { GRAD(s1, s2, s3, sx, se, sy, s0) GRAD(t1, t2, t3, tx, te, ty, t0) GRAD(w1, w2, w3, wx, we, wy, w0) s32 S = fix(s0), T = fix(t0), W = fix(w0), Sx = fix(sx), Tx = fix(tx), Wx = fix(wx), Se = fix(se), Te = fix(te), We = fix(we), Sy = fix(sy), Ty = fix(ty), Wy = fix(wy);
      W64(HI2(S, T), HI2(W, 0)); W64(HI2(Sx, Tx), HI2(Wx, 0)); W64(LO2(S, T), LO2(W, 0)); W64(LO2(Sx, Tx), LO2(Wx, 0)); W64(HI2(Se, Te), HI2(We, 0)); W64(HI2(Sy, Ty), HI2(Wy, 0)); W64(LO2(Se, Te), LO2(We, 0)); W64(LO2(Sy, Ty), LO2(Wy, 0)); } }
  else if (how & TEXED) { GRAD(a->s * 32, b->s * 32, c->s * 32, sx, se, sy, s0) GRAD(a->t * 32, b->t * 32, c->t * 32, tx, te, ty, t0) s32 S = fix(s0), T = fix(t0), Sx = fix(sx), Tx = fix(tx), Se = fix(se), Te = fix(te), Sy = fix(sy), Ty = fix(ty);
      W64(HI2(S, T), 0); W64(HI2(Sx, Tx), 0); W64(LO2(S, T), 0); W64(LO2(Sx, Tx), 0); W64(HI2(Se, Te), 0); W64(HI2(Sy, Ty), 0); W64(LO2(Se, Te), 0); W64(LO2(Sy, Ty), 0); } }
static float area(const Vx *a, const Vx *b, const Vx *c) { return (b->x - a->x) * (c->y - a->y) - (c->x - a->x) * (b->y - a->y); }
/* four corners, clockwise as seen from outside; not drawn if it is turned away */
static void quad(const Vx *a, const Vx *b, const Vx *c, const Vx *d, u8 how) { if (area(a, b, c) + area(a, c, d) <= .02f) return; tri(a, b, c, how); tri(a, c, d, how); }
/* ---- light ---- */
typedef struct { float r, g, b; } Rgb;
static Rgb rgb16(u16 c) { Rgb o; o.r = (c >> 11) * 255 / 31.f; o.g = (c >> 6 & 31) * 255 / 31.f; o.b = (c >> 1 & 31) * 255 / 31.f; return o; }
static const V3 sun = {-.42f, -.52f, .744f}; static float bright = 1;
static float light_(float x, float y, float z) { float d = x * sun.x + y * sun.y + z * sun.z; if (d < 0) d *= .35f; return (.50f + .672f * d) * bright; }      /* 1 for what faces the eye */
static void lit_(Vx *v, const Rgb *c, float l) { float r = c->r * l, g = c->g * l, b = c->b * l; if (l < 1) { g *= 1 - (1 - l) * .14f; b *= 1 - (1 - l) * .30f; }        /* what is in the shade is warmer: light comes back from the wood */ v->r = r > 255 ? 255 : r; v->g = g > 255 ? 255 : g; v->b = b > 255 ? 255 : b; }
/* ---- the eye ---- */
static void see_(Vx *o, const Cam *c, float x, float y, float z) { float k = c->d / (c->d - z); o->x = EDGE + c->cx + (x - c->cx) * k; o->y = EDGE + c->cy + (y - c->cy) * k; o->w = k; }
/* ---- textures: each 40 x 40 at most, a byte a dot through the picture's own palette ---- */
#define NTEX 72
#define TEXB 1600
static struct { u16 key; u32 used; } tx[NTEX]; static u8 *txmem; static u16 tlut[256] ALIGN16; static u32 txuse; static u8 tlutok; static u8 wood[32 * 32] ALIGN16, shad[1] ; 
static const void *loaded;
static const u16 signs[9][13] = {
#include "signs.h"
};
/* a button's sign on the lower left of a tile whose picture is at a, h dots high */
static void stamp(u8 *a, u16 stride, int h, u8 sign) { int x, y; for (y = 0; y < 13; y++) for (x = 0; x < 13; x++) if (signs[sign - 1][y] >> (15 - x) & 1) a[(y + h - 15) * stride + x + 2] = sign == 1 ? DX_ACCENT : sign == 2 ? 6 : sign < 7 ? 9 : 5; }
#define SIGN_(i, c) ((i) < 6 ? "\2\1\5\3\4\6"[i] : (c) == 1 ? 7 : 9)
void t3_stamp(u8 *a, u16 stride, u8 h, u8 i, u8 c) { stamp(a, stride, h, SIGN_(i, c)); }        /* for the flat rack */
static u8 *face(u8 tile, u8 kind, u8 rk, u8 sign) { u16 key = tile | (u16)kind << 8 | rk << 11 | (u16)sign << 12; u8 i, k = 0, *p; static u8 t[56 * 64]; const DxSize *z = DZ;
  for (i = 0; i < NTEX; i++) { if (tx[i].used && tx[i].key == key) { tx[i].used = ++txuse; return txmem + i * TEXB; } if (tx[i].used < tx[k].used) k = i; }
  if (tx[k].used) { go(); rdp_wait(); loaded = 0; } tx[k].key = key; tx[k].used = ++txuse; p = txmem + k * TEXB; { u8 *a = t + 8 * 56 + 8; int w = rk ? z->rw : z->sq, h = rk ? z->rh : z->sq, x, y, st = rk ? 40 : 24; u8 o = dx_opt; dx_opt &= ~DX_RAISED; if (rk) dx_rack(a, 56, z, tile, kind == DX_LAST ? DX_MARKED : 0); else dx_tile(a, 56, z, tile, kind, 0); dx_opt = o;
    { u8 g = a[(h >> 1) * 56 + 1]; for (y = 0; y < h; y++) for (x = 0; x < 6; x++) { u8 *q = a + y * 56; if (x + y < 6 || x + h - 1 - y < 6) q[x] = q[w - 1 - x] = g; } }        /* square corners: the model has its own */
    if (sign) stamp(a, 56, h, sign);
    for (y = 0; y < h; y++) memcpy(p + y * st, a + y * 56, st); cache_out(p, TEXB); } return p; }
static void load(const u8 *p, u8 fmt, u8 line, u8 w, u8 h, u8 wrap) { if (loaded == p) return; loaded = p; want(8); PUT(0x28ULL << 56); SYNC PUT(0x3DULL << 56 | (u64)fmt << 53 | 1ULL << 51 | (u64)(line * 8 - 1) << 32 | PHYS(p)); PUT(0x35ULL << 56 | (u64)fmt << 53 | 1ULL << 51 | (u64)line << 41 | 7ULL << 24 | (wrap ? 5 << 14 | 5 << 4 : 1 << 19 | 1 << 9)); PUT(0x26ULL << 56); PUT(0x34ULL << 56 | 7ULL << 24 | (u64)(w - 1) << 14 | (h - 1) << 2);
  PUT(0x35ULL << 56 | (u64)fmt << 53 | 1ULL << 51 | (u64)line << 41 | (wrap ? 5 << 14 | 5 << 4 : 1 << 19 | 1 << 9)); PUT(0x32ULL << 56 | (u64)(w - 1) << 14 | (h - 1) << 2); }
static void colors_in(void) { if (tlutok) return; tlutok = 1; loaded = 0; want(8); SYNC PUT(0x3DULL << 56 | 2ULL << 51 | 255ULL << 32 | PHYS(tlut)); PUT(0x35ULL << 56 | 2ULL << 53 | 256ULL << 32 | 6ULL << 24); PUT(0x26ULL << 56); PUT(0x30ULL << 56 | 6ULL << 24 | 255ULL << 14); PUT(0x26ULL << 56); }
void t3_colors(void) { u16 i; if (cmd) rdp_wait(); for (i = 0; i < NTEX; i++) tx[i].used = 0; }
/* ---- a tile ---- */
/* m: where its footprint's corner is, how large (1: as its texture has it), how it leans; w, h, tall: its size; b: how much of its face the bevel takes. snap: the face onto whole dots, so that a letter is as sharp as flat */
typedef struct { V3 at; float size, ax, ay; } Pose;
static u8 shade_;       /* the tile's letter: no two pieces of wood are quite the same */
static u8 hidden_;      /* sides that need not be drawn, for another tile stands there: 1 right, 2 front, 4 left */
static void block(const Cam *c, const Pose *m, u8 w, u8 h, float tall, float b, const u8 *tex, u8 st, u8 snap) { Vx v[12]; u8 i, side; float hw = w * .5f, hh = h * .5f, s = m->size, ca = 1, sa = 0, cb = 1, sb = 0; Rgb col = rgb16(vid_16(tex[(h >> 1) * st + 1])), sidec; if (m->ax || m->ay) { sa = m->ax; ca = 1 - sa * sa * .5f; sb = m->ay; cb = 1 - sb * sb * .5f; }        /* small angles */
  float tone = 1 - (float)((tex[(h >> 1) * st + 1] + shade_ * 5) % 7) * .006f; col.r *= tone; col.g *= tone; col.b *= tone * (1 - (shade_ % 3) * .008f);
  sidec.r = col.r * .98f; sidec.g = col.g * .93f; sidec.b = col.b * .84f;
#define TURN(x, y, z, X, Y, Z) { float y1 = (y) * ca - (z) * sa, z1 = (y) * sa + (z) * ca; X = (x) * cb + z1 * sb; Y = y1; Z = z1 * cb - (x) * sb; }
  for (i = 0; i < 12; i++) { u8 k = i & 3; float ring = i < 4 ? b : 0, z = i < 4 ? tall : i < 8 ? tall - b * .8f : 0, x = (k == 1 || k == 2 ? hw - ring : ring - hw) * s, y = (k > 1 ? hh - ring : ring - hh) * s, X, Y, Z; z *= s; if (snap) { X = x; Y = y; Z = z; } else TURN(x, y, z, X, Y, Z) see_(&v[i], c, m->at.x + X, m->at.y + Y, m->at.z + Z); }
  if (snap) { float dx = flo(v[0].x + .5f) - v[0].x, dy = flo(v[0].y + .5f) - v[0].y; for (i = 0; i < 12; i++) { v[i].x += dx; v[i].y += dy; } v[1].x = v[2].x = v[0].x + w - 2 * b; v[2].y = v[3].y = v[0].y + h - 2 * b; v[1].y = v[0].y; v[3].x = v[0].x; }
  { static const s8 nx[4] = {0, 1, 0, -1}, ny[4] = {-1, 0, 1, 0}; Rgb cc; float X, Y, Z, l; Vx q[4]; 
    for (side = 0; side < 8; side++) { u8 j = (side + 1) & 3, k = side & 3; const Vx *a = &v[side < 4 ? 4 + j : j], *b_ = &v[side < 4 ? 4 + k : k], *c_ = &v[side < 4 ? 8 + k : 4 + k], *d = &v[side < 4 ? 8 + j : 4 + j]; const Rgb *q_ = side < 4 ? &sidec : &col; u32 r_, g_, b2; if (side < 4 && hidden_ << 1 >> side & 1) continue; if (area(a, b_, c_) + area(a, c_, d) <= .02f) continue; if (side < 4) TURN(nx[k], ny[k], 0, X, Y, Z) else TURN(nx[k] * .62f, ny[k] * .62f, .78f, X, Y, Z) l = light_(X, Y, Z); if (side > 3) l = 1 + (l - 1) * (l > 1 ? EDGY * 1.5f : EDGY);
      else { Vx e[4]; e[0] = *a; e[1] = *b_; e[2] = *c_; e[3] = *d; for (i = 0; i < 4; i++) lit_(&e[i], q_, l * (i < 2 ? 1.12f : .72f)); mode(MO_SHADE); tri(&e[0], &e[1], &e[2], SHADED); tri(&e[0], &e[2], &e[3], SHADED); continue; }
      mode(MO_PLAIN); { Vx e; lit_(&e, q_, l); r_ = (u32)e.r; g_ = (u32)e.g; b2 = (u32)e.b; } want(2); SYNC PUT(0x3AULL << 56 | r_ << 24 | g_ << 16 | b2 << 8 | 255); tri(a, b_, c_, 0); tri(a, c_, d, 0); }
    colors_in(); load(tex, 2, st >> 3, st, h, 0);
    if (snap) { for (i = 0; i < 4; i++) { v[i].s = (i == 1 || i == 2 ? w - b : b) + .5f; v[i].t = (i > 1 ? h - b : b) + .5f; } cc.r = cc.g = 255 * tone; cc.b = cc.r * (1 - (shade_ % 3) * .008f); for (i = 0; i < 4; i++) lit_(&v[i], &cc, 1 - FALL * ((i == 1 || i == 2) + (i > 1))); mode(MO_LIT); quad(&v[0], &v[1], &v[2], &v[3], SHADED | TEXED); }
    else { TURN(0, 0, 1, X, Y, Z) l = light_(X, Y, Z); cc.r = cc.g = cc.b = 255; for (i = 0; i < 4; i++) { lit_(&v[i], &cc, l * (1.02f - FALL * ((i == 1 || i == 2) + (i > 1)))); v[i].s = i == 1 || i == 2 ? w - b : b; v[i].t = i > 1 ? h - b : b; } mode(MO_TEXB); quad(&v[0], &v[1], &v[2], &v[3], SHADED | TEXED | DEEP_); } (void)q; } }
/* the same for a tile that lies square to the picture, as nearly all do: what is seen of it has level upper and lower edges, and one command draws such a piece where triangles need two. A third of the time */
static void trap(float l0, float r0, float y0, float l1, float r1, float y1, u8 how) { s32 h = (s32)flo(y0 * 4), l = (s32)flo(y1 * 4); float q0 = h * .25f, hy = 1.f / ((l - h) * .25f), sl = (l1 - l0) * hy, sr = (r1 - r0) * hy, fy = flo(q0) - q0; fresh_(4 + (how & SHADED ? 8 : 0) + (how & TEXED ? 8 : 0)); stat_tri++; stat_px += (u32)((r0 - l0 + r1 - l1) * .5f * (y1 - y0));
  W64((u32)(0x08 | how) << 24 | 1 << 23 | (l & 0x3FFF), (l & 0x3FFF) << 16 | (h & 0x3FFF)); W64(fix(r1), 0); W64(fix(l0 + fy * sl), fix(sl)); W64(fix(r0 + fy * sr), fix(sr)); }
/* a color and what it changes by for each dot to the right and down; the left edge upright, or no change to the right */
static void light3(const Rgb *c, const Rgb *x, const Rgb *y, float fy) { s32 R = fix(c->r + fy * y->r), G_ = fix(c->g + fy * y->g), B = fix(c->b + fy * y->b), Rx = fix(x->r), Gx = fix(x->g), Bx = fix(x->b), Ry = fix(y->r), Gy = fix(y->g), By = fix(y->b); const s32 A = 255 << 16;
  W64(HI2(R, G_), HI2(B, A)); W64(HI2(Rx, Gx), HI2(Bx, 0)); W64(LO2(R, G_), LO2(B, A)); W64(LO2(Rx, Gx), LO2(Bx, 0)); W64(HI2(Ry, Gy), HI2(By, 0)); W64(HI2(Ry, Gy), HI2(By, 0)); W64(LO2(Ry, Gy), LO2(By, 0)); W64(LO2(Ry, Gy), LO2(By, 0)); }
static float edgel[4], sidel[4]; static u8 lights; static const Rgb none_ = {0, 0, 0};
static void prim(const Rgb *c, float l) { Vx e; lit_(&e, c, l); SYNC PUT(0x3AULL << 56 | (u32)e.r << 24 | (u32)e.g << 16 | (u32)e.b << 8 | 255); }
static void strip_(float x0, float y0, float x1, float y1) { u32 a, b, c, d; if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 < 0) x1 = 0; if (y1 < 0) y1 = 0; a = (u32)(x0 + .5f) * 4, b = (u32)(y0 + .5f) * 4, c = (u32)(x1 + .5f) * 4, d = (u32)(y1 + .5f) * 4; if (c <= a || d <= b) return; stat_px += (u32)((x1 - x0) * (y1 - y0)); PUT(0x36ULL << 56 | (u64)c << 44 | (u64)d << 32 | a << 12 | b); }
static void tile_(const Cam *c, const V3 *at, float s, u8 w, u8 h, float tall, float b, const u8 *tex, u8 st) { float xl[3], xr[3], yt[3], yb[3], dx, dy, tone; u8 i; Rgb col = rgb16(vid_16(tex[(h >> 1) * st + 1])), sc;
  if (!lights) { static const s8 nx[4] = {0, 1, 0, -1}, ny[4] = {-1, 0, 1, 0}; lights = 1; for (i = 0; i < 4; i++) { float l = light_(nx[i] * .62f, ny[i] * .62f, .78f); edgel[i] = 1 + (l - 1) * (l > 1 ? EDGY * 1.5f : EDGY); sidel[i] = light_(nx[i], ny[i], 0); } }
  tone = 1 - (float)((tex[(h >> 1) * st + 1] + shade_ * 5) % 7) * .006f; col.r *= tone; col.g *= tone; col.b *= tone * (1 - (shade_ % 3) * .008f); sc.r = col.r * .98f; sc.g = col.g * .93f; sc.b = col.b * .84f;
  for (i = 0; i < 3; i++) { float ring = i ? 0 : b, z = at->z + (i == 0 ? tall : i == 1 ? tall - b * .8f : 0) * s, k = c->d / (c->d - z), hx = (w * .5f - ring) * s * k, hy = (h * .5f - ring) * s * k, mx = EDGE + c->cx + (at->x - c->cx) * k, my = EDGE + c->cy + (at->y - c->cy) * k; xl[i] = mx - hx; xr[i] = mx + hx; yt[i] = my - hy; yb[i] = my + hy; }
  dx = flo(xl[0] + .5f) - xl[0]; dy = flo(yt[0] + .5f) - yt[0]; for (i = 0; i < 3; i++) { xl[i] += dx; xr[i] += dx; yt[i] += dy; yb[i] += dy; } xr[0] = xl[0] + w - 2 * b; yb[0] = yt[0] + h - 2 * b; xl[1] = xl[0] - b; xr[1] = xr[0] + b; yt[1] = flo(yt[1] + .5f); yb[1] = flo(yb[1] + .5f);        /* whole dots, so that all have the same edges */
  /* the sides */
  want(80); { u8 f; for (f = 0; f < 2; f++) { float a0 = f ? yb[1] : yt[2], a1 = f ? yb[2] : yt[1], l0; Rgb g, e; Vx q, t; if (f && (hidden_ & 2) || a1 - a0 < .3f) continue; mode(MO_SHADE); lit_(&q, &sc, sidel[f * 2] * (f ? 1.12f : .72f)); lit_(&t, &sc, sidel[f * 2] * (f ? .72f : 1.12f)); g.r = q.r; g.g = q.g; g.b = q.b; l0 = 1 / (a1 - a0); e.r = (t.r - q.r) * l0; e.g = (t.g - q.g) * l0; e.b = (t.b - q.b) * l0;
      { u8 u = f ? 1 : 2, o = f ? 2 : 1; trap(xl[u], xr[u], a0, xl[o], xr[o], a1, SHADED); l0 = flo(a0 * 4) * .25f; light3(&g, &none_, &e, flo(l0) - l0); } } }
  mode(MO_PLAIN); if (!(hidden_ & 1) && xr[2] > xr[1]) { prim(&sc, sidel[1]); strip_(xr[1], (yt[1] + yt[2]) * .5f, xr[2], yb[1]); } if (!(hidden_ & 4) && xl[2] < xl[1]) { prim(&sc, sidel[3]); strip_(xl[2], (yt[1] + yt[2]) * .5f, xl[1], yb[1]); }
  /* the bevels: those at the sides whole, the upper and lower one over their ends */
  prim(&col, edgel[1]); strip_(xr[0], yt[1], xr[1], yb[1]); prim(&col, edgel[3]); strip_(xl[1], yt[1], xl[0], yb[1]); if (yt[0] - yt[1] > .3f) { prim(&col, edgel[0]); trap(xl[1], xr[1], yt[1], xl[0], xr[0], yt[0], 0); } if (yb[1] - yb[0] > .3f) { prim(&col, edgel[2]); trap(xl[0], xr[0], yb[0], xl[1], xr[1], yb[1], 0); }
  /* the face, dot for dot */
  colors_in(); load(tex, 2, st >> 3, st, h, 0); mode(MO_LIT); want(24); { Rgb q, e; float a = 255 * tone; s32 S = fix((b + .5f) * 32); q.r = q.g = a; q.b = a * (1 - (shade_ % 3) * .008f); e.r = e.g = -a * FALL / (w - 2 * b); e.b = e.r; trap(xl[0], xr[0], yt[0], xl[0], xr[0], yb[0], SHADED | TEXED); light3(&q, &e, &e, 0);
    W64(HI2(S, S), 0); W64(32 << 16, 0); W64(LO2(S, S), 0); W64(0, 0); W64(32, 0); W64(32, 0); W64(0, 0); W64(0, 0); } }
/* ---- shadows on the board: for a square and its gap 13 x 13 dots, drawn twice as large, by which of the squares round it have tiles (7 of the 3 x 3: the light comes from the upper left) ---- */
static u8 *patch, patchok[128]; static float ramp2(float d, float soft_) { return d <= -soft_ ? 0 : d >= soft_ ? 1 : .5f + d * .5f / soft_; }
static u8 *shade_of(u8 mask) { u8 *p, x, y, a, b; p = patch + mask * 16 * 14; if (patchok[mask]) return p; patchok[mask] = 1; { float fx[2][3][14], fy[2][3][14]; u8 k; for (k = 0; k < 2; k++) for (a = 0; a < 3; a++) for (x = 0; x < 14; x++) { float o = k ? 1.5f : 5, w = k ? 2.5f : 5.5f, ox = (a - 1) * 25 + o; fx[k][a][x] = ramp2(x * 2 - ox, w) * ramp2(ox + 24 - x * 2, w); fy[k][a][x] = ramp2(x * 2 - ox, w) * ramp2(ox + 24 - x * 2, w); }
    for (y = 0; y < 14; y++) for (x = 0; x < 14; x++) { float s[2] = {0, 0}, t; for (k = 0; k < 2; k++) for (a = 0; a < 3; a++) for (b = 0; b < 3; b++) if (mask >> (a * 3 + b) & 1) s[k] += fx[k][b][x] * fy[k][a][y]; for (k = 0; k < 2; k++) if (s[k] > 1) s[k] = 1; t = s[0] * .72f + s[1] * .4f; p[y * 16 + x] = t > 1 ? 255 : (u8)(t * 255); } } cache_out(p, 16 * 14); return p; }
static void dark(u8 a) { static u8 now = 0; want(2); SYNC PUT(0x3AULL << 56 | a); }
static void rect(float x, float y, float w, float h, float tw, float th) { want(2); if (x < 0 || y < 0) return; stat_px += (u32)(w * h); PUT(0x24ULL << 56 | (u64)(u32)((x + w) * 4) << 44 | (u64)(u32)((y + h) * 4) << 32 | (u32)(x * 4) << 12 | (u32)(y * 4)); PUT((u64)(u32)(tw / w * 1024) << 16 | (u32)(th / h * 1024)); }
/* the shadow of one tile by itself, for the rack and for those in the air: 32 x 32, soft for a sixth of it at each side */
static u8 blob[32 * 32] ALIGN16; static void blob_make(void) { u8 x, y; for (y = 0; y < 32; y++) for (x = 0; x < 32; x++) blob[y * 32 + x] = (u8)(255 * ramp2(x - 5.f, 5) * ramp2(26.f - x, 5) * ramp2(y - 5.f, 5) * ramp2(26.f - y, 5)); cache_out(blob, 1024); }
static void cast(float x, float y, float w, float h, u8 a) { load(blob, 4, 4, 32, 32, 0); mode(MO_DARK); dark(a); rect((s16)(EDGE + x - w * .16f), (s16)(EDGE + y - h * .16f), (s16)(w * 1.32f), (s16)(h * 1.32f), 31, 31); }
/* ---- the rack: its outline from the side, drawn along its length ---- */
static const Rgb woodc = {150, 92, 50};
#define RY0 (L->ry - 8)          /* its back's upper edge */
#define RY1 (L->ry + 45)        /* and the ledge's lower one */
#define RX0 (L->rx - 11)
#define RX1 (L->rx + 6 * L->rp + L->rw + 11)
typedef struct { s8 y, z; } Pt;
static void sweep(const Pt *o, u8 n, float y0, float x0, float x1, float gain, float last) { Vx v[2][12], cap; u8 i, k; float ny[12], nz[12]; for (i = 0; i + 1 < n; i++) { float dy = o[i + 1].y - o[i].y, dz = o[i + 1].z - o[i].z, q = dy * dy + dz * dz, g = q; u8 t; for (t = 0; t < 12; t++) g = (g + q / g) * .5f; ny[i] = -dz / g; nz[i] = dy / g; } ny[n - 1] = ny[n - 2]; nz[n - 1] = nz[n - 2];
  for (i = 0; i < n; i++) for (k = 0; k < 2; k++) { u8 p = i ? i - 1 : 0; float a = (ny[i] + ny[p]) * .5f, b = (nz[i] + nz[p]) * .5f, l, h; l = .42f + .72f * (b * .72f - a * .69f); h = b * .93f - a * .37f; h *= h; h *= h; h *= h;       /* and what it mirrors */ Vx *q = &v[k][i]; l = (1 + (l - 1) * ROUND + h * h * GLEAM) * gain * (k ? .90f : 1.06f); see_(q, &rcam, k ? x1 : x0, y0 + o[i].y, o[i].z); q->s = (k ? x1 : x0) * .25f; q->t = o[i].y + o[i].z * .5f + 16; if (i == n - 1) l *= last; lit_(q, &woodc, l); } (void)cap;
  load(wood, 4, 4, 32, 32, 1); mode(MO_WOOD); for (i = 0; i + 1 < n; i++) quad(&v[0][i], &v[1][i], &v[1][i + 1], &v[0][i + 1], SHADED | TEXED | DEEP_); }
static V3 slot_at(u8 i, u8 up) { V3 p; p.x = L->rx + i * L->rp + L->rw * .5f; p.y = L->ry + L->rh * .5f - 8 - (up ? 6 : 0); p.z = up ? 7 : 0; return p; }
/* the crest and the back that slopes down to the groove; the lip in front of it, round */
static const Pt crest[] = {{0, -4}, {0, 1}, {1, 4}, {3, 6}, {5, 5}, {6, 2}, {7, 0}}, back_[] = {{7, 0}, {24, -2}, {47, -4}}, lip[] = {{41, 6}, {42, 10}, {44, 13}, {46, 13}, {49, 11}, {52, 8}, {55, 4}, {57, 0}};
static void rack_(void) { u8 i, h; float y0 = RY0; if (!rackon) return; cast(RX0 + 40, y0 + 8, RX1 - RX0 - 66, RY1 - y0 + 4, SHADOW * 3 / 4); sweep(back_, 3, y0, RX0, RX1, .84f, .3f); sweep(crest, 7, y0, RX0, RX1, 1.05f, 1);
  for (i = 0; i < 7; i++) if (place_[i].tile != 255 && !place_[i].away) { V3 a = slot_at(i, 0); cast(a.x - L->rw * .5f + 4, a.y - L->rh * .5f + 6, L->rw + 1, L->rh, SHADOW); }
  for (h = 0; h < 2; h++) for (i = 0; i < 7; i++) { Pose p; u8 up = (place_[i].flags & 1) != 0; if (place_[i].tile == 255 || place_[i].away || up != h) continue; p.at = slot_at(i, up); p.size = 1; p.ax = p.ay = 0; { float k = (rcam.d - RTALL - p.at.z) / rcam.d; p.size = k; } shade_ = place_[i].tile;
    if (up) { Vx v[4]; Rgb c = rgb16(vid_16(DX_ACCENT)); u8 j; for (j = 0; j < 4; j++) { see_(&v[j], &rcam, p.at.x + (j == 1 || j == 2 ? 21.5f : -21.5f), p.at.y + (j > 1 ? 22 : -22), p.at.z); lit_(&v[j], &c, 1.15f); } mode(MO_SHADE); quad(&v[0], &v[1], &v[2], &v[3], SHADED); }
    hidden_ = 0; tile_(&rcam, &p.at, p.size, L->rw, L->rh, RTALL, 2, face(place_[i].tile, place_[i].flags & 2 ? DX_LAST : DX_TILE, 1, signs_ ? SIGN_(i, signs_) : 0), 40); }
  sweep(lip, 8, y0, RX0 - 1, RX1 + 1, 1.05f, .8f); }
/* ---- the board ---- */
static u8 tiled(s16 r, s16 c) { return r >= 0 && c >= 0 && r < 15 && c < 15 && cell[r << 4 | c].tile != 0 && !cell[r << 4 | c].away; }
/* the squares lie a little deeper than the lines between them: their upper and left edge is in the shade, the lower and right one catches light */
static void veil(u16 c, u8 a) { mode(MO_VEIL); want(2); SYNC PUT(0x3AULL << 56 | (u32)c << 24 | (u32)c << 16 | c << 8 | a); }
#define BAR(x, y, w, h) (0x36ULL << 56 | (u64)((x + w) * 4) << 44 | (u64)((y + h) * 4) << 32 | (u32)((x) * 4) << 12 | (y) * 4)
static void sunk(s16 r0, s16 r1, s16 c0, s16 c1) { u8 k, i, n = 0; s16 r, c, x = EDGE + L->bx, y = EDGE + L->by; u64 at[225]; if (r1 > 14) r1 = 14; if (c1 > 14) c1 = 14; for (r = r0; r <= r1; r++) for (c = c0; c <= c1; c++) { i = r << 4 | c; if (cell[i].tile && !cell[i].away || i == cur && side == P_HIST) continue; at[n++] = (u64)(c * 100) << 44 | (u64)(r * 100) << 32 | (u32)(c * 100) << 12 | r * 100; }
  for (k = 0; k < 3; k++) { u64 a = k < 2 ? BAR(x + k, y + k, 24 - k, 1) : BAR(x + 1, y + 23, 23, 1), b = k < 2 ? BAR(x + k, y + k + 1, 1, 23 - k) : BAR(x + 23, y + 1, 1, 22); veil(k == 2 ? 255 : 0, k == 0 ? SINK1 : k == 1 ? SINK2 : RIM); for (i = 0; i < n; i++) { want(2); PUT(a + at[i]); PUT(b + at[i]); } stat_px += n * 46; } }
static void board_(const Box *b) { s16 r, c, r0 = (b->y0 - L->by - 6) / 25 - 1, r1 = (b->y1 - L->by + 14) / 25, c0 = (b->x0 - L->bx - 6) / 25 - 1, c1 = (b->x1 - L->bx + 6) / 25; if (r0 < 0) r0 = 0; if (c0 < 0) c0 = 0; if (r1 > 15) r1 = 15; if (c1 > 15) c1 = 15; sunk(r0, r1, c0, c1);
  for (r = r0; r <= r1; r++) for (c = c0; c <= c1; c++) { u16 m = 0; s8 i, j; for (i = -1; i < 2; i++) for (j = -1; j < 2; j++) if (tiled(r + i, c + j)) m |= 1 << ((i + 1) * 3 + j + 1); m &= 0x7F; if (!(m & 0x1F)) continue; load(shade_of((u8)m), 4, 2, 16, 14, 0); if (mode_ != MO_DARK) { mode(MO_DARK); dark(SHADOW); } rect(EDGE + L->bx + c * 25, EDGE + L->by + r * 25, c == 15 ? 10 : 25, r == 15 ? 10 : 25, c == 15 ? 5 : 12.5f, r == 15 ? 5 : 12.5f); }
  if (r1 > 14) r1 = 14; for (r = r0; r <= r1; r++) { s16 k; for (k = 0; k < 15; k++) { c = k & 1 ? 14 - (k >> 1) : k >> 1; if (c < c0 || c > c1 || !tiled(r, c)) continue; { Pose p; u8 i = r << 4 | c; p.at.x = L->bx + c * 25 + 12; p.at.y = L->by + r * 25 + 12; p.at.z = 0; p.size = (bcam.d - TALL) / bcam.d; p.ax = p.ay = 0; shade_ = cell[i].tile; hidden_ = tiled(r, c + 1) | tiled(r + 1, c) << 1 | tiled(r, c - 1) << 2; tile_(&bcam, &p.at, p.size, 24, 24, TALL, 2, face(cell[i].tile, cell[i].kind, 0, 0), 24); hidden_ = 0; } } } }
/* ---- tiles on their way: from the rack to the board and back, from above for MAGPIE's play and for new tiles, from place to place when the rack is mixed. Nothing waits for them: the game goes on, and they are where they
   belong at once if it wants something else there ---- */
typedef struct { u8 on, tile, kind, cell, slot, big; u32 t0; u16 dur; V3 a, b; float sa, sb, high; Box was; } Flight; static Flight fl[14]; static u8 quiet; static struct { u8 tile, cell; } gone[7]; static u8 ngone; static u8 drops; static u32 dropt;
static V3 cell_at(u8 i) { V3 p; p.x = L->bx + (i & 15) * 25 + 12; p.y = L->by + (i >> 4) * 25 + 12; p.z = 0; return p; }
#define SLOWLY (side == P_HIST && viewn == 255 && !quiet)
static void land(Flight *f) { if (!f->on) return; f->on = 0; if (f->cell != 255) cell[f->cell].away = 0; if (f->slot != 255) place_[f->slot].away = 0; }
static void cancel(u8 c, u8 sl) { u8 i; for (i = 0; i < 14; i++) if (fl[i].on && ((c != 255 && fl[i].cell == c) || (sl != 255 && fl[i].slot == sl))) land(&fl[i]); }
static Flight *fly(u8 tile, u8 kind, u8 c, u8 sl, V3 a, float sa, u16 wait, u16 dur, float high, u8 big) { u8 i; Flight *f; for (i = 0; i < 14 && fl[i].on; i++) ; if (i == 14) return 0; f = &fl[i]; f->on = 1; f->tile = tile; f->kind = kind; f->cell = c; f->slot = sl; f->big = big; f->t0 = now_ms() + wait; f->dur = dur; f->high = high; f->a = a; f->sa = sa; f->was.x1 = f->was.x0 = 0; if (c != 255) { f->b = cell_at(c); f->sb = big ? 24 / 38.f : 1; cell[c].away = 1; } else { f->b = slot_at(sl, 0); f->sb = big ? 1 : 38 / 24.f; place_[sl].away = 1; } return f; }
/* where it is now: 0 to 1 of its way */
static void pose(const Flight *f, Pose *p, Cam *c) { s32 t = (s32)(now_ms() - f->t0); float u = t <= 0 ? 0 : t >= f->dur ? 1 : (float)t / f->dur, e = u * u * (3 - 2 * u), v = 1 - e, w; if (f->cell != 255 && f->a.x == f->b.x && f->a.y == f->b.y) e = u * u, v = 1 - e;
  p->at.x = f->a.x * v + f->b.x * e; p->at.y = f->a.y * v + f->b.y * e; p->at.z = f->a.z * v + f->b.z * e + f->high * 4 * u * (1 - u); p->size = f->sa * v + f->sb * e; w = 4 * u * (1 - u); p->ax = -.20f * w; p->ay = (f->b.x > f->a.x ? .16f : f->b.x < f->a.x ? -.16f : .05f) * w; w = (p->at.y - 380) / 30; w = w < 0 ? 0 : w > 1 ? 1 : w; c->cx = bcam.cx + (rcam.cx - bcam.cx) * w; c->cy = bcam.cy + (rcam.cy - bcam.cy) * w; c->d = bcam.d + (rcam.d - bcam.d) * w; }
#define SHSIZE ((f->big ? 39 : 25) * p.size + 6)
static void around(const Flight *f, Box *b) { Pose p; Cam c; Vx v; float r; pose(f, &p, &c); see_(&v, &c, p.at.x, p.at.y, p.at.z); r = (f->big ? 20 : 13) * p.size * v.w + 9; b->x0 = (s16)(v.x - EDGE - r); b->x1 = (s16)(v.x - EDGE + r + 1); b->y0 = (s16)(v.y - EDGE - r - 3); b->y1 = (s16)(v.y - EDGE + r + 3); { float s = SHSIZE * .68f, z = p.at.z * .33f + 3; s16 x = (s16)(p.at.x + z - s) - 1, y = (s16)(p.at.y + z - s) - 1; if (x < b->x0) b->x0 = x; if (y < b->y0) b->y0 = y; x = (s16)(p.at.x + z + s) + 2; y = (s16)(p.at.y + z + s) + 2; if (x > b->x1) b->x1 = x; if (y > b->y1) b->y1 = y; } }
static void flights_(const Box *b) { u8 i; for (i = 0; i < 14; i++) if (fl[i].on) { Flight *f = &fl[i]; Pose p; Cam c; Box a; const u8 *t; if ((s32)(now_ms() - f->t0) < 0) continue; around(f, &a); if (a.x0 >= b->x1 || a.x1 <= b->x0 || a.y0 >= b->y1 || a.y1 <= b->y0) continue; pose(f, &p, &c); t = face(f->tile, f->kind, f->big, 0);
    { float s = SHSIZE, z = p.at.z * .25f; s -= 6; cast(p.at.x - s * .5f + z * 1.3f + 2, p.at.y - s * .5f + z * 1.3f + 2, s, s, (u8)(SHADOW * .85f / (1 + p.at.z * .02f))); shade_ = f->tile; }
    for (soft = 0; soft < 2; soft++) block(&c, &p, f->big ? 38 : 24, f->big ? 39 : 24, f->big ? RTALL : TALL, 2, t, f->big ? 40 : 24, 0); soft = 0; } }
u8 t3_tick(void) { u8 i, any = 0; u32 t = now_ms(); if (opt.flat) return 0; for (i = 0; i < 14; i++) if (fl[i].on) { Flight *f = &fl[i]; Box b; any = 1; if (f->was.x1 > f->was.x0) g_mark(f->was.x0, f->was.y0, f->was.x1 - f->was.x0, f->was.y1 - f->was.y0); around(f, &b); g_mark(b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0); f->was = b; if ((s32)(t - f->t0) >= f->dur) { u8 c = f->cell; land(f); if (c != 255) g_mark(L->bx + (c & 15) * 25 - 4, L->by + (c >> 4) * 25 - 9, 40, 47); } } if (any) vid_flush(); return any; }
void t3_set(u8 i, u8 tile, u8 kind) { s16 r = i >> 4, c = i & 15; u8 k, was = cell[i].tile; if (was == tile && cell[i].kind == kind) return; if (was != tile) cancel(i, 255); if (SLOWLY && was != tile) {
    if (!tile && cell[i].kind == DX_PLACED && ngone < 7) { gone[ngone].tile = was & 0x80 ? 0 : was; gone[ngone++].cell = i; }
    else if (!was && kind == DX_PLACED) { for (k = 0; k < np && psq[k] != i; k++) ; if (k < np) { Flight *f = fly(tile & 0x80 ? tile : tile, DX_TILE, i, 255, slot_at(pslot[k], held == pslot[k]), 1, 0, 170, 46, 1); } }
    else if (!was && kind == DX_LAST) { V3 a = cell_at(i); u32 t = now_ms(); if (t - dropt > 60) drops = 0; dropt = t; a.z = 120; fly(tile, kind, i, 255, a, 1, drops++ * 55, 210, 0, 0); } }
  cell[i].tile = tile; cell[i].kind = kind; g_mark(L->bx + c * 25 - 4, L->by + r * 25 - 9, 40, 47); }
void t3_rack(const u16 *w, u8 held_, u8 marked, u8 chord_) { u8 i, j, was[7], from[7], n = 0; for (i = 0; i < 7; i++) { was[i] = place_[i].tile; from[i] = 255; }
  for (i = 0; i < 7; i++) if ((u8)w[i] != was[i]) { cancel(255, i); n++; }
  if (SLOWLY && n) for (i = 0; i < 7; i++) { u8 t = (u8)w[i]; if (t == was[i] || t == 255) continue; for (j = 0; j < ngone && gone[j].tile != t; j++) ; if (j < ngone) { V3 a = cell_at(gone[j].cell); gone[j].tile = 254; place_[i].tile = t; fly(t, DX_TILE, 255, i, a, 24 / 38.f, 0, 170, 46, 1); continue; }
      for (j = 0; j < 7 && !(was[j] == t && (u8)w[j] != t); j++) ; if (j < 7) { was[j] = 253; fly(t, DX_TILE, 255, i, slot_at(j, 0), 1, 0, 200, i < j ? 26 : 12, 1); } else { V3 a = slot_at(i, 0); a.z = 110; a.y -= 1; fly(t, DX_TILE, 255, i, a, 1, i * 45, 220, 0, 1); } }
  ngone = 0; for (i = 0; i < 7; i++) { place_[i].tile = (u8)w[i]; place_[i].flags = (held_ == i) | (marked >> i & 1) << 1; } signs_ = chord_; if (side != P_TITLE) quiet = 0; g_mark(RX0 - 8, RY0 - 6, RX1 - RX0 + 16, L->h - RY0 + 6); }
void t3_clear(void) { u8 i; for (i = 0; i < 14; i++) fl[i].on = 0; memset(cell, 0, sizeof cell); for (i = 0; i < 7; i++) { place_[i].tile = 255; place_[i].away = 0; } ngone = 0; quiet = 1; }
void t3_show_rack(u8 on) { if (on && !rackon) quiet = 0; rackon = on; }
/* ---- all of it, where the flat picture is new ---- */
static u32 t_begin; u32 t3_loads;
/* the rooms it needs, taken once and before the words */
void t3_init(void) { cmd = cp = room(NCMD * 2 * 8); txmem = room(NTEX * TEXB + 16); patch = room(128 * 16 * 14); }
static void start_(void) { u16 i; static u8 at_all; t_begin = count_(); rcam.cx = (RX0 + RX1) * .5f; rcam.cy = L->ry + 20 - 300; rcam.d = 600;
  if (!at_all) { blob_make(); u32 r = 12345; u16 k; static u8 row[32]; at_all = 1; for (k = 0; k < 1024; k++) { u8 x = k & 31; if (!x) { u8 j; r = r * 1103515245 + 12345; for (j = 0; j < 32; j++) row[j] = 200 + (r >> 20 & 31); } r = r * 1103515245 + 12345; { u8 y = k >> 5; static const s8 way[32] = {0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 2, 1, 1, 1, 0, 0, 0, 0, -1, -1, -1, -1, -1, -1, -1, 0, 0, 0, 0, 0, 0}; u32 q = ((y + way[x]) & 31) * 2654435761u; u8 t = q >> 27; wood[k] = 255 - GRAIN * t / 31 - (t > 27 ? 24 : 0) - (r >> 24 & 7); } } cache_out(wood, 1024); }
  { u32 d = 0; for (i = 0; i < 128; i++) { u32 v = (u32)vid_16(i * 2) << 16 | vid_16(i * 2 + 1); d |= v ^ ((u32 *)tlut)[i]; ((u32 *)tlut)[i] = v; } if (d) cache_out(tlut, 512); }
  tlutok = 0; loaded = 0; mode_ = MO_NONE; stat_px = stat_tri = t3_loads = 0; want(8); SYNC PUT(0x3FULL << 56 | 2ULL << 51 | (u64)(FBW - 1) << 32 | PHYS(vid_fb)); }
/* the flat picture, a rectangle of it: pieces of 64 x 32 bytes, as much as the chip's memory for textures holds beside the palette, copied by it four dots at a time */
static void copy(const Box *b) { s16 x, y; want(4); SYNC PUT(0x2DULL << 56 | (u64)(FBW * 4) << 12 | FBH * 4); colors_in(); mode(MO_COPY); loaded = 0; PUT(0x3DULL << 56 | 2ULL << 53 | 1ULL << 51 | 599ULL << 32 | PHYS(vid_ram));
  for (y = b->y0; y < b->y1; y += 32) for (x = b->x0; x < b->x1; x += 64) { u32 x1 = (x + 64 > b->x1 ? b->x1 : x + 64) - 1, y1 = (y + 32 > b->y1 ? b->y1 : y + 32) - 1; want(10); PUT(0x28ULL << 56); SYNC PUT(0x35ULL << 56 | 2ULL << 53 | 1ULL << 51 | 8ULL << 41 | 7ULL << 24); PUT(0x26ULL << 56); PUT(0x34ULL << 56 | (u64)x << 46 | (u64)y << 34 | 7ULL << 24 | x1 << 14 | y1 << 2); PUT(0x35ULL << 56 | 2ULL << 53 | 1ULL << 51 | 8ULL << 41); PUT(0x32ULL << 56 | (u64)x << 46 | (u64)y << 34 | x1 << 14 | y1 << 2);
    PUT(0x24ULL << 56 | (u64)(EDGE + x1) << 46 | (u64)(EDGE + y1) << 34 | (u32)(EDGE + x) << 14 | (u32)(EDGE + y) << 2); PUT((u64)x << 53 | (u64)y << 37 | 4 << 26 | 1 << 10); t3_loads++; } }
/* the picture's edges beside a rectangle: the colors there go on */
static void fill(s16 x0, s16 y0, s16 x1, s16 y1, u8 color) { u32 c = vid_16(color); want(4); SYNC PUT(0x2FULL << 56 | 3ULL << 52); PUT(0x37ULL << 56 | c << 16 | c); PUT(0x36ULL << 56 | (u64)((x1 - 1) * 4) << 44 | (u64)((y1 - 1) * 4) << 32 | (u32)(x0 * 4) << 12 | y0 * 4); mode_ = MO_NONE; }
static void edges(const Box *b) { s16 y, e, w = L->w, h = L->h, x0 = b->x0 ? b->x0 + EDGE : 0, x1 = b->x1 == w ? FBW : b->x1 + EDGE; u8 left = b->x0 < L->panx; if (b->x0 && b->x1 != w && b->y0 && b->y1 != h) return; want(2); SYNC PUT(0x2DULL << 56 | (u64)(FBW * 4) << 12 | FBH * 4);
  if (!b->x0) fill(0, EDGE + b->y0, EDGE, EDGE + b->y1, DX_GROUND); if (b->x1 == w) for (y = b->y0; y < b->y1; y = e) { u8 c = vid_ram[y * w + w - 1]; for (e = y + 1; e < b->y1 && vid_ram[e * w + w - 1] == c; e++) ; fill(EDGE + w, EDGE + y, FBW, EDGE + e, c); }
  if (!b->y0) fill(x0, 0, x1, EDGE, left ? DX_GROUND : vid_ram[w - 1]); if (b->y1 == h) fill(x0, EDGE + h, x1, FBH, left ? DX_GROUND : vid_ram[h * w - 1]); }
/* n rectangles that do not overlap; models: what stands on the board's side is drawn too */
void t3_picture(const Box *a, u8 n) { u8 i; if (!n) return; start_(); { u32 k; for (k = i = 0; i < n; i++) k += (a[i].x1 - a[i].x0) * (a[i].y1 - a[i].y0); cache_out(vid_ram, 16384); (void)k; }
  for (i = 0; i < n; i++) edges(&a[i]), copy(&a[i]);
  if (!opt.flat) for (i = 0; i < n; i++) { const Box *b = &a[i]; s16 y1 = b->y1 >= L->h ? L->h + EDGE : b->y1; if (b->x0 >= L->panx) continue; want(2); SYNC PUT(0x2DULL << 56 | (u64)((EDGE + b->x0) * 4) << 44 | (u64)((EDGE + b->y0) * 4) << 32 | (u64)((EDGE + b->x1) * 4) << 12 | (EDGE + y1) * 4); if (b->y0 < L->by + 15 * 25 + 12) board_(b); if (b->y1 > RY0 - 6) rack_(); flights_(b); }
  go(); t3_cpu = count_() - t_begin; t3_px = stat_px; t3_tris = stat_tri; }
