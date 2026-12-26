/* Tiles and rack as models on the drawing chip, with its depth buffer and its lights, over the flat canvas of video_wii.c.
   Places are units of the picture (t3.h), height toward the eye in the same. The view is a slanting one without a vanishing point: every model has its own matrix, which says where a point of its face, and a unit of its height, come to
   lie on the screen; so the tiles show their sides as if the eye hung over the board, somewhat toward the player, and every letter lies alike on the picture's dots.
   The picture is drawn four times as large, in six pieces of 240 x 240 dots, for the chip's own memory holds only 640 x 528, and its copier makes one dot of each four. The panel lies dot for dot. The picture is 720 dots wide, which the
   chip can hand over only in two parts. The pointer is laid over the finished picture, so that when nothing else moves only that is done again. See DESIGN.md, Picture */
#include <string.h>
#include "hw.h"
#include "gx.h"
#include "app.h"
#include "../screen/vid.h"
#include "../dxtiles/dxtiles.h"
#include "t3.h"
#include "pad.h"
#define DZ (&dx_size[2])
#define L vid.l
Geo geo;
#define SQ geo.sq
#define BX geo.bx
#define BY geo.by
#define RX geo.rx
#define RY geo.ry
#define RP geo.rp
#define RK geo.rk
#define BK (SQ / 25)
#define TS (SQ - BK)            /* a tile's side on the board */
#define MX (BX + 7.5f * SQ)     /* the board's middle */
#define MY (BY + 7.5f * SQ)
#define TALL (9 * BK)           /* a tile's height on the board */
#define RTALL (11 * RK)         /* and on the rack, where it is larger */
#define FAR_ 1300.f             /* how high the eye is over the board, */
#define DOWN_ 900.f             /* and how far below the board's middle */
#define BOARDEND (vid.mode ? (geo.px - 4) / geo.ux : BX + 15 * SQ + 5)
#define SINK1 (vid.light ? 184 : 146)              /* of 256: the squares' upper and left edge, first dot */
#define SINK2 (vid.light ? 226 : 204)              /* second dot */
#define RIM (vid.light ? 150 : 24)      /* of 256: how much lighter their lower and right edge is */
#define DARK1 (vid.light ? 84 : 116)    /* of 255: the shadow close to a tile, */
#define DARK2 (vid.light ? 92 : 128)    /* and the wide soft one */
typedef struct { float x, y, z; } V3;
extern u8 *vid_ram; u32 t3_n, t3_cpu, t3_all, t3_worst; 
/* ---- what there is ---- */
static struct { u8 tile, kind, away; } cell[240]; static struct { u8 tile, flags, away; float up; } place_[7];  /* 255: no tile. away: it is still on its way there; up: how far a held one has risen */ static u8 signs_, rackon;
static u8 want_ = 1, shadnew = 1;
/* ---- numbers ---- */
static float root(float q) { float g = q > 1 ? q : 1; u8 i; for (i = 0; i < 14; i++) g = (g + q / g) * .5f; return g; }
static float flo(float f) { s32 i = (s32)f; return (float)(i > f ? i - 1 : i); }
static float sin_(float a) { float s = 1; while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; if (a < 0) { a = -a; s = -1; } if (a > 1.5707963f) a = 3.14159265f - a; { float q = a * a; return s * a * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72)))); } }
#define COS(a) sin_((a) + 1.5707963f)
/* ---- the models: lists of commands that are made once ---- */
typedef struct { u8 *at; u32 n; } List; static u8 *lp; static List m_tile, m_big, m_rack;
static void l8(int v) { *lp++ = v; } static void l16(int v) { *lp++ = v >> 8; *lp++ = v; }
static void vert(float x, float y, float z, float nx, float ny, float nz, float s, float t) { float g = root(nx * nx + ny * ny + nz * nz); l16((s32)(x * 64 + (x < 0 ? -.5f : .5f))); l16((s32)(y * 64 + (y < 0 ? -.5f : .5f))); l16((s32)(z * 64 + (z < 0 ? -.5f : .5f))); l8((s32)(nx / g * 63.9f)); l8((s32)(ny / g * 63.9f)); l8((s32)(nz / g * 63.9f)); l16((s32)(s * 8192)); l16((s32)(t * 8192)); }
static void begin_(List *l, u32 room_) { l->at = lp = room(room_); } static void end_(List *l) { while ((u32)lp & 31) *lp++ = 0; l->n = lp - l->at; cache_out(l->at, l->n); }
/* a tile w x h with round corners and edges, its middle's foot at 0. Rings from the foot to the face, each 4 corners of 5 points */
#define ARC 5
#define RIN (4 * ARC)
static void ringp(float w, float h, float r, float in, u8 i, float *x, float *y, float *nx, float *ny) { u8 c = i % RIN / ARC, k = i % RIN % ARC; float a = (c * 90 + 180 + k * 90.f / (ARC - 1)) * .01745329f, q = r - in; if (q < .2f) q = .2f; *nx = COS(a); *ny = sin_(a); *x = (c == 1 || c == 2 ? w * .5f - r : r - w * .5f) + *nx * q; *y = (c > 1 ? h * .5f - r : r - h * .5f) + *ny * q; }
static void tile_make(List *l, float w, float h, float tall, float tw, float th, float bev) { static const float at[6][3] = {{.7f, 0, -.12f}, {0, .16f, .02f}, {0, 1, .04f}, {.13f, 2, .55f}, {.48f, 3, 1.3f}, {1, 4, 7}};        /* each: how far in (of bev), what height, how much the light's direction points up */
  float zz[5] = {0, tall * .16f, tall - bev, tall - bev * .42f, 0}; u8 k, i; float r = tall > 11.5f || w > 36 ? 4.f * RK : 3.f * BK, x, y, nx, ny; zz[4] = tall; begin_(l, 8192);
  for (k = 0; k < 5; k++) { l8(0x98); l16((RIN + 1) * 2); for (i = 0; i <= RIN; i++) { s8 j; for (j = 1; j >= 0; j--) { const float *a = at[k + j]; float z = k + j == 1 ? zz[1] : k + j == 3 ? tall - bev * .52f : k + j == 4 ? tall - bev * .13f : k + j == 5 ? tall : k + j == 0 ? 0 : tall - bev; ringp(w, h, r, a[0] * bev, i, &x, &y, &nx, &ny); vert(x, y, z, nx, ny, a[2], (x + w * .5f) / tw, (y + h * .5f) / th); } } }
  l8(0xA0); l16(RIN + 2); vert(0, 0, tall, 0, 0, 1, w * .5f / tw, h * .5f / th); for (i = 0; i <= RIN; i++) { ringp(w, h, r, bev, i, &x, &y, &nx, &ny); vert(x, y, tall, nx, ny, 7, (x + w * .5f) / tw, (y + h * .5f) / th); } end_(l); }
/* ---- the rack: its outline from the side, drawn along its length. Each point: down the screen from the rack's upper edge, depth, and which way it looks (down the screen, up) ---- */
#define RX0 (RX - 12 * RK)
#define RX1 (RX + 6 * RP + geo.rw + 12 * RK)
#define RY0 (RY - 9 * RK)
#define RMX ((RX0 + RX1) * .5f)
typedef struct { float y, z, ny, nz; } Pt;
static const Pt outline[] = {{-8, 20, -.95f, .2f}, {-7.6f, 25, -.8f, .5f}, {-6.4f, 28, -.4f, .9f}, {-4.8f, 29, .1f, 1}, {-3.2f, 28.4f, .5f, .8f}, {-2, 27, .8f, .55f}, {4, 22, .8f, .55f}, {33, -2, .8f, .55f}, {34, -3, -.2f, .9f}, {35, 12, -.9f, .4f}, {35.6f, 17, -.75f, .65f}, {36.8f, 20, -.35f, .93f}, {38.6f, 21, .15f, 1}, {41, 20, .5f, .84f}, {44, 16, .78f, .58f}, {47, 9, .95f, .25f}, {48.5f, 0, 1, -.1f}};
#define NOUT (sizeof outline / sizeof outline[0])
static void rack_make(void) { static const float ex[6] = {0, .7f, 2.4f, 2.4f, .7f, 0}, el[6] = {-1.4f, -.7f, 0, 0, .7f, 1.4f}; u8 s, i; begin_(&m_rack, 8192); for (s = 0; s < 5; s++) { l8(0x98); l16(NOUT * 2); for (i = 0; i < NOUT; i++) { u8 j; for (j = 0; j < 2; j++) { u8 k = s + j; const Pt *p = &outline[i]; float e = k < 3 ? ex[k] : -ex[k], sh = 1 - (2.4f - ex[k]) * .06f, x = (k < 3 ? RX0 : RX1) + e, y = 18 + (p->y - 18) * sh + (2.4f - ex[k]) * .4f; vert(x - RMX, y * RK, p->z * RK, el[k], p->ny, p->nz, (x - RX0) * .0068f / RK, (p->y - p->z * .8f + 30) * .012f); } } } end_(&m_rack); }
/* ---- textures ---- */
#define BW 712                  /* the canvas: the board's part, and all of it */
#define BH 768
static Tex t_board, t_pan, t_wood, t_blob, t_s1, t_s2, t_big, t_hand;       /* the canvas' two parts; wood; a soft round-edged spot; the board's two shadows; the four times as large picture, made small; the pointer */
static void put32(u8 *base, u16 stride4, int x, int y, u32 c) { u8 *b = base + ((y >> 2) * stride4 + (x >> 2)) * 64 + ((y & 3) * 4 + (x & 3)) * 2; b[0] = c; b[1] = c >> 24; b[32] = c >> 16; b[33] = c >> 8; }      /* 4 x 4 dots: first all A and R, then all G and B */
static u32 mul(u32 c, u32 m) { u32 r = (c >> 24) * m >> 8, g = (c >> 16 & 255) * m >> 8, b = (c >> 8 & 255) * m >> 8; if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255; return r << 24 | g << 16 | b << 8 | 255; }
static u32 lift_(u32 c, u32 a) { u32 r = c >> 24, g = c >> 16 & 255, b = c >> 8 & 255; r += (255 - r) * a >> 8; g += (255 - g) * a >> 8; b += (255 - b) * a >> 8; return r << 24 | g << 16 | b << 8 | 255; }
/* the squares lie a little deeper than the lines between them: their upper and left edge is in the shade, the lower and right one catches light; and the lamp over the board is brighter at its upper left */
static u32 relief(int x, int y, u32 c) { int X = x - L->bx, Y = y - L->by, r, q, a, b, e; u32 m; if (X < 0 || Y < 0 || X >= 675 || Y >= 675) return c; q = X / 45; r = Y / 45; a = X - q * 45; b = Y - r * 45; m = 272 - ((X + Y) * 19 >> 9); if (a > 43 || b > 43) return mul(c, m); if (tarrow && (r << 4 | q) == cur && side == P_HIST) return c; e = a < b ? a : b; if (e < 2) return mul(c, m * SINK1 >> 8); if (e == 2) return mul(c, m * SINK2 >> 8); if (a > 42 || b > 42) return lift_(mul(c, m), RIM); return mul(c, m); }
void t3_dots(s16 x0, s16 y0, s16 x1, s16 y1) { s16 x, y, w = L->w; u8 i, j, pan; const Tex *t; x0 &= ~3; y0 &= ~3; pan = x0 >= BW; t = pan ? &t_pan : &t_board; for (y = y0; y < y1; y += 4) { u8 *o = (u8 *)t->at + ((y >> 2) * (t->w >> 2) + ((pan ? x0 - BW : x0) >> 2)) * 64, *o0 = o; for (x = x0; x < x1; x += 4, o += 64) { const u8 *p = vid_ram + y * w + x; u8 flat = opt.flat || pan || y + 3 < L->by || y >= L->by + 675;
      for (j = 0; j < 4; j++, p += w) for (i = 0; i < 4; i++) { u32 c = vid_rgba[p[i]]; u8 k = (j * 4 + i) * 2; if (!flat) c = relief(x + i, y + j, c); o[k] = 255; o[k + 1] = c >> 24; o[k + 32] = c >> 16; o[k + 33] = c >> 8; } } cache_out(o0, o - o0); } }
#define NTEX 80
#define FTEX (60 * 60 * 4)
static struct { u16 key; u32 used; } tx[NTEX]; static u8 *txmem; static u32 txuse;
static const u16 signs[2][15][13] = {
#include "signs.h"
};
/* while R is held on a pad: the sign of the button that stands for this tile, on the tile's lower left, twice as large as in the panel. Colors: video_wii.c */
static const u8 signcol[11] = {2, 3, 4, 4, 6, 6, 6, 6, 5, 4, 4};
static void stamp(u8 *a, u16 stride, int h, u8 sign) { int x, y; for (y = 0; y < 26; y++) for (x = 0; x < 26; x++) if (signs[1][sign - 1][y >> 1] >> (15 - (x >> 1)) & 1) a[(y + h - 29) * stride + x + 3] = (in_kind == H_GC ? signcol[sign - 1] : 4) + 6; }
#define SIGN_(i) ("\7\5\6\10\2\1\3"[i])        /* arrows left, up, down, right, B, A, X: signs' numbers, from 1 */
void t3_stamp(u8 *a, u16 stride, u8 h, u8 i, u8 c) { stamp(a, stride, h, SIGN_(i)); }           /* for the flat rack */
static Tex *face(u8 tile, u8 kind, u8 rk, u8 sign) { static Tex o; u16 key = tile | (u16)kind << 8 | rk << 11; u8 i, k = 0, *p; static u8 t[80 * 80]; const DxSize *z = DZ; o.fmt = TF_RGBA8; o.wrap = 0; o.w = o.h = rk ? 60 : 44; o.linear = 1;
  for (i = 0; i < NTEX; i++) { if (tx[i].used && tx[i].key == key) { tx[i].used = ++txuse; o.at = txmem + i * FTEX; return &o; } if (tx[i].used < tx[k].used) k = i; }
  tx[k].key = key; tx[k].used = ++txuse; p = o.at = txmem + k * FTEX; { u8 *a = t + 8 * 80 + 8; int w = rk ? z->rw : z->sq, h = rk ? z->rh : z->sq, x, y; u8 q = dx_opt, g; u32 c; dx_opt &= ~DX_RAISED; if (rk) dx_rack(a, 80, z, tile, kind == DX_LAST ? DX_MARKED : 0); else dx_tile(a, 80, z, tile, kind, 0); dx_opt = q; g = a[(h >> 1) * 80 + 1];
    for (y = 0; y < h; y++) for (x = 0; x < 10; x++) { u8 *q_ = a + y * 80; if (x + y < 10 || x + h - 1 - y < 10) q_[x] = q_[w - 1 - x] = g; }         /* square corners: the model has its own */
    
    if (sign) stamp(a, 80, h, sign);
    for (y = 0; y < o.h; y++) for (x = 0; x < o.w; x++) { c = vid_rgba[a[(y < h ? y : h - 1) * 80 + (x < w ? x : w - 1)]]; put32(p, o.w / 4, x, y, c); } cache_out(p, FTEX); } return &o; }
void t3_colors(void) { u16 i; if (txmem) gx_wait(); for (i = 0; i < NTEX; i++) tx[i].used = 0; want_ = 1; }
static u32 rnd_; static u32 rn(void) { rnd_ = rnd_ * 1664525 + 1013904223; return rnd_ >> 8; }
static float noise(int x, int y, int px, int py) { u32 h; x = (x % px + px) % px; y = (y % py + py) % py; h = (x * 73856093u) ^ (y * 19349663u); h = (h ^ h >> 13) * 1274126177u; return (h >> 16 & 1023) / 1023.f; }
static float smooth_(float x, float y, int px, int py) { float fx = flo(x), fy = flo(y), a = x - fx, b = y - fy, p, q; int X = (int)fx, Y = (int)fy; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); p = noise(X, Y, px, py) * (1 - a) + noise(X + 1, Y, px, py) * a; q = noise(X, Y + 1, px, py) * (1 - a) + noise(X + 1, Y + 1, px, py) * a; return p * (1 - b) + q * b; }
static void textures(void) { int x, y; u8 *p; t_wood.w = 256; t_wood.h = 64; t_wood.fmt = TF_RGBA8; t_wood.wrap = 1; t_wood.linear = 1; p = t_wood.at = room(256 * 64 * 4);
  for (y = 0; y < 64; y++) for (x = 0; x < 256; x++) { float w = smooth_(x / 64.f, y / 8.f, 4, 8), ring = y / 64.f * 7 + w * 1.7f, g, f; g = ring - flo(ring); g = g < .75f ? g / .75f : (1 - g) / .25f; f = smooth_(x / 16.f, y, 16, 64) * .6f + smooth_(x / 4.f, y, 64, 64) * .4f; g = .74f + .2f * g + .22f * (f - .5f); { float r = 172 * g, gr = 104 * g * (.96f + .04f * g), b = 58 * g * .96f; put32(p, 64, x, y, (u32)r << 24 | (u32)gr << 16 | (u32)b << 8 | 255); } } cache_out(p, 256 * 64 * 4);
  t_blob.w = t_blob.h = 32; t_blob.fmt = TF_I8; t_blob.linear = 1; p = t_blob.at = room(1024); for (y = 0; y < 32; y++) for (x = 0; x < 32; x++) { float a = (x < 16 ? x : 31 - x) / 9.f, b = (y < 16 ? y : 31 - y) / 9.f; a = a > 1 ? 1 : a * a * (3 - 2 * a); b = b > 1 ? 1 : b * b * (3 - 2 * b); p[((y >> 2) * 4 + (x >> 3)) * 32 + (y & 3) * 8 + (x & 7)] = (u8)(255 * a * b); } cache_out(p, 1024);
  /* the pointer: an arrow, white with a dark edge and a soft shadow, its point at 6, 4 of 64 x 64. Each dot from 16 looks */
  { static const s16 ar[7][2] = {{6, 4}, {6, 42}, {15, 34}, {22, 50}, {30, 46}, {23, 31}, {35, 30}}; t_hand.w = t_hand.h = 64; t_hand.fmt = TF_RGBA8; t_hand.linear = 1; p = t_hand.at = room(64 * 64 * 4);
    for (y = 0; y < 64; y++) for (x = 0; x < 64; x++) { int in = 0, edge = 0, sh = 0, k; u32 al, w; for (k = 0; k < 16; k++) { float X = x + (k & 3) * .25f + .125f, Y = y + (k >> 2) * .25f + .125f, d = 99; u8 i, c = 0; for (i = 0; i < 7; i++) { float ax = ar[i][0], ay = ar[i][1], bx = ar[(i + 1) % 7][0], by = ar[(i + 1) % 7][1], ux = bx - ax, uy = by - ay, t = ((X - ax) * ux + (Y - ay) * uy) / (ux * ux + uy * uy), q; if ((ay > Y) != (by > Y) && X < (bx - ax) * (Y - ay) / (by - ay) + ax) c ^= 1; t = t < 0 ? 0 : t > 1 ? 1 : t; q = root((X - ax - t * ux) * (X - ax - t * ux) + (Y - ay - t * uy) * (Y - ay - t * uy)); if (q < d) d = q; } if (c) in++; else if (d < 2.2f) edge++; }
      { float dx = x - 24 + 0.f, dy = y - 32 + 0.f; (void)dx; (void)dy; sh = 0; } al = (in + edge) * 255 / 16; w = in + edge ? 20 + in * 235 / (in + edge) : 0; { u8 *b = p + ((y >> 2) * 16 + (x >> 2)) * 64 + ((y & 3) * 4 + (x & 3)) * 2; b[0] = al; b[1] = w; b[32] = w; b[33] = w; } (void)sh; } cache_out(p, 64 * 64 * 4); } }
/* ---- light and the eye ---- */
static float camx, camy, zoom = 1, fx_, fy_;            /* where the eye has moved to, how much larger the board is, and round which point */
static void light_board(void) { gx_light(0, -.42f, -.52f, .744f, 0, 0, 1, 0xA8ABB0FF, 1, 0, 0, 1, 0, 0); gx_light(1, -.68f, -.73f, .06f, -.68f, -.73f, .06f, 0xFFFFFFFF, 0, 1, 0, 1, 0, 0); gx_light(2, -.42f, -.52f, .744f, -.225f, -.279f, .934f, 0xFFFFFFFF, 0, 0, 1, 18, 0, -17); gx_konst(110, 100, 78, 255); }
static void light_rack(void) { gx_light(0, -.30f, .10f, .95f, 0, 0, 1, 0xFFFFFFFF, 1, 0, 0, 1, 0, 0); gx_light(1, -.55f, -.80f, .25f, -.55f, -.80f, .25f, 0xFFFFFFFF, 0, 1, 0, 1, 0, 0); gx_light(2, -.30f, .1f, .95f, -.17f, .35f, .92f, 0xFFFFFFFF, 0, 0, 1, 14, 0, -13); gx_konst(110, 100, 78, 255); }
/* the light all round, warm where the lamp does not reach, and the lamp's own; no two tiles are quite the same */
static void tone(u8 tile, u32 amb) { u32 k = 255 - (tile * 5 % 7) * 2; gx_ambient(amb, k << 24 | (k - (tile % 3)) << 16 | (k - (tile % 4)) << 8 | 255); }
#define AMB_B 0x857A6AFF
#define AMB_R 0x706452FF
/* a tile on a square: at (cx, cy), the middle of the square. m: 1 while the eye moves, else the face lies on whole dots */
static void mtx_cell(float *o, float cx, float cy) { float sx = (cx - MX - camx) / FAR_, sy = (MY + DOWN_ + camy - cy) / FAR_, X = cx, Y = cy, ox = sx * TALL, oy = -sy * TALL; if (zoom == 1 && !camx && !camy) { ox = flo(ox * geo.ux * 2 + .5f) / (geo.ux * 2); oy = flo(oy * 2 + .5f) * .5f; } sx = ox / TALL; sy = oy / TALL; X = fx_ + (X - fx_) * zoom; Y = fy_ + (Y - fy_) * zoom; o[0] = zoom; o[1] = 0; o[2] = sx * zoom; o[3] = X; o[4] = 0; o[5] = zoom; o[6] = sy * zoom; o[7] = Y; o[8] = 0; o[9] = 0; o[10] = 1; o[11] = 0; }
static const float n_up[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, n_lean[9] = {1, 0, 0, 0, .5f, .866f, 0, -.866f, .5f};
/* a tile on the rack leans back by 60 degrees: down its face is down the screen, dot for dot, and what lies behind the face shows above it */
#define RACKZ (38 * RK)
static void mtx_slot(float *o, u8 i) { float cx = RX + i * RP + geo.rw * .5f, sx = (cx - RMX) / 520, ox = sx * RTALL, up = place_[i].up; o[0] = 1; o[1] = 0; o[2] = sx; o[3] = cx - ox; o[4] = 0; o[5] = 1; o[6] = .5f; o[7] = RY + geo.rh * .5f - .5f * RTALL - 6 * RK * up; o[8] = 0; o[9] = -.8f; o[10] = .5f; o[11] = RACKZ - .8f * geo.rh * .5f - .5f * RTALL + 6 * RK * up; }
/* ---- shadows of the tiles that lie: their outlines, moved away from the lamp, made small and soft ---- */
static u8 tiled(s16 r, s16 c) { return r >= 0 && c >= 0 && r < 15 && c < 15 && cell[r << 4 | c].tile != 0 && !cell[r << 4 | c].away; }
static void shadows(void) { u8 k, i, j; Tex a; shadnew = 0; gx_z(Z_OFF); gx_vp(480, 480); gx_scissor(0, 0, 480, 480); gx_ortho(BX - 24, BY - 24, 480, 480); for (k = 0; k < 2; k++) { Tex *o = k ? &t_s2 : &t_s1; gx_ortho(BX - 24, BY - 24, 480, 480); float d = (k ? 5.5f : 1.5f) * BK, g = k ? 1.5f : 1, o1 = 1.5f * BK; gx_mode(M_PLAIN); gx_konst(255, 255, 255, 255); for (i = 0; i < 225; i++) { u8 r = i / 15, c = i % 15; if (tiled(r, c)) gx_quad(BX + c * SQ + d - (tiled(r, c - 1) ? o1 : 0), BY + r * SQ + d - (tiled(r - 1, c) ? o1 : 0), TS + (tiled(r, c - 1) ? o1 : 0), TS + (tiled(r - 1, c) ? o1 : 0), 0, 0, 0, 0, 0); }
    gx_copytex(o->at, 0, 0, 480, 480, CTF_R8, 240 / 8 * 32, 1, 1); gx_ortho(0, 0, 480, 480);
    for (j = 0; j < (k ? 3 : 1); j++) { float q = j == 2 ? 1.2f : j ? 1.5f : g; gx_tex(0, o); gx_mode(M_ADD); gx_konst(64, 64, 64, 255); for (i = 0; i < 4; i++) gx_quad(0, 0, 240, 240, 0, (i & 1 ? q : -q) / 240, (i & 2 ? q : -q) / 240, 1 + (i & 1 ? q : -q) / 240, 1 + (i & 2 ? q : -q) / 240); gx_copytex(o->at, 0, 0, 240, 240, CTF_R8, 240 / 8 * 32, 0, 1); } } (void)a; }
/* a soft spot under something */
static void cast(float x, float y, float w, float h, u8 a) { gx_tex(0, &t_blob); gx_mode(M_DARK); gx_konst(0, 0, 0, a); gx_quad(x - w * .16f, y - h * .16f, w * 1.32f, h * 1.32f, 0, 0, 0, 1, 1); }
/* the pointer, and the tile that it carries */
static struct { u8 on; float x, y, roll; } hand; static struct { u8 on, tile, fresh; float x, y, lean, up, size; u32 t; } carry; static struct { s16 x, y, w, h; } hov; static u8 over_ = 1;     /* over_: the pointer has moved: the finished picture is enough */
/* ---- tiles on their way: from the rack to the board and back, from above for MAGPIE's play and for new tiles, from place to place when the rack is mixed. Nothing waits for them: the game goes on, and they are where they
   belong at once if it wants something else there ---- */
typedef struct { u8 on, tile, kind, cell, slot, big; u32 t0; u16 dur; V3 a, b; float sa, sb, high; } Flight; static Flight fl[14]; static u8 quiet; static struct { u8 tile, cell; } gone[7]; static u8 ngone; static u8 drops; static u32 dropt;
static V3 cell_at(u8 i) { V3 p; p.x = BX + (i & 15) * SQ + TS * .5f; p.y = BY + (i >> 4) * SQ + TS * .5f; p.z = 0; return p; }
static V3 slot_at(u8 i, u8 up) { V3 p; p.x = RX + i * RP + geo.rw * .5f; p.y = RY + geo.rh * .5f - (up ? 6 * RK : 0); p.z = 0; return p; }
#define SLOWLY (side == P_HIST && viewn == 255 && !quiet)
static u32 cam_t; static float cam_x, cam_y; static u8 cam_on;
static void land(Flight *f) { if (!f->on) return; f->on = 0; if (f->cell != 255) { cell[f->cell].away = 0; shadnew = 1; } if (f->slot != 255) place_[f->slot].away = 0; want_ = 1; }
static void cancel(u8 c, u8 sl) { u8 i; for (i = 0; i < 14; i++) if (fl[i].on && ((c != 255 && fl[i].cell == c) || (sl != 255 && fl[i].slot == sl))) land(&fl[i]); }
static Flight *fly(u8 tile, u8 kind, u8 c, u8 sl, V3 a, float sa, u16 wait, u16 dur, float high, u8 big) { u8 i; Flight *f; for (i = 0; i < 14 && fl[i].on; i++) ; if (i == 14) return 0; f = &fl[i]; f->on = 1; f->tile = tile; f->kind = kind; f->cell = c; f->slot = sl; f->big = big; f->t0 = now_ms() + wait; f->dur = dur; f->high = high; f->a = a; f->sa = sa; if (c != 255) { f->b = cell_at(c); f->sb = big ? TS / geo.rw : 1; cell[c].away = 1; } else { f->b = slot_at(sl, 0); f->sb = big ? 1 : geo.rw / TS; place_[sl].away = 1; } return f; }
static float nearrack(float x, float y) { float a = (x - RX + 40) / 36, b = (y - RY + 26) / 36; if (b < a) a = b; return a < 0 ? 0 : a > 1 ? 1 : a; }      /* 1: over the rack, where tiles lean */
/* where one is now, as a matrix for its model and one for its light; returns how high it is */
static float mtx_fly(const Flight *f, float *o, float *n, V3 *at, float *size) { s32 t = (s32)(now_ms() - f->t0); float u = t <= 0 ? 0 : t >= f->dur ? 1 : (float)t / f->dur, e = u * u * (3 - 2 * u), v = 1 - e, w, ax, ay, s, r, cx, cy, sx, sy, ca, sa, cb, sb, h = f->big ? RTALL : TALL, X, Y, z; if (f->cell != 255 && f->a.x == f->b.x && f->a.y == f->b.y) e = u * u, v = 1 - e;
  X = f->a.x * v + f->b.x * e; Y = f->a.y * v + f->b.y * e; z = f->a.z * v + f->b.z * e + f->high * 4 * u * (1 - u); s = (f->sa * v + f->sb * e) * FAR_ / (FAR_ - 1.6f * z); w = 4 * u * (1 - u); if (f->a.x == f->b.x && f->a.y == f->b.y) { ax = .5f * v; ay = ((f->tile * 7 + f->cell) % 5 - 2) * .14f * v; } else { ax = -.42f * w; ay = (f->b.x > f->a.x ? .38f : -.38f) * w; }
  r = nearrack(X, Y); sx = (X - MX) / FAR_ * (1 - r) + (X - RMX) / 520 * r; sy = -(MY + DOWN_ - Y) / FAR_ * (1 - r) + .5f * r; ca = COS(ax); sa = sin_(ax); cb = COS(ay); sb = sin_(ay); cx = X + z * sx; cy = Y - z * .69f - r * .5f * h * s;
  { /* turned round its middle, then seen aslant */ float R[9] = {cb, sa * sb, ca * sb, 0, ca, -sa, -sb, sa * cb, ca * cb}; u8 i; for (i = 0; i < 9; i++) n[i] = R[i]; for (i = 0; i < 3; i++) { o[i] = s * (R[i] + R[6 + i] * sx); o[4 + i] = s * (R[3 + i] + R[6 + i] * sy); o[8 + i] = s * R[6 + i]; } o[3] = cx - o[2] * h * .5f + s * sx * h * .5f; o[7] = cy - o[6] * h * .5f + s * sy * h * .5f; o[11] = 60 + z + h * .5f - o[10] * h * .5f; }
  at->x = X; at->y = Y; at->z = z; *size = s; return z; }
#define LOWER 10                /* its face, which is higher, comes to lie under the hand */
/* the carried one: over the board as large as a square's tile, over the rack as large as the rack's; it leans the way it is drawn */
static void mtx_carry(float *o, float *n, V3 *at, float *size) { Flight f; float r = nearrack(carry.x, carry.y); f.big = 1; f.tile = 3; f.cell = 255; f.a.x = f.b.x = carry.x; f.a.y = f.b.y = carry.y + LOWER; f.a.z = f.b.z = carry.up; f.sa = f.sb = TS / geo.rw * (1 - r) + r; f.high = 0; f.t0 = now_ms(); f.dur = 1; f.cell = 254; f.b.x += .001f; (void)r; mtx_fly(&f, o, n, at, size); { u8 i; float a = carry.lean, c = COS(a), s = sin_(a), m[3]; for (i = 0; i < 3; i++) { m[0] = o[i * 4]; m[2] = o[i * 4 + 2]; o[i * 4] = m[0] * c - m[2] * s; o[i * 4 + 2] = m[0] * s + m[2] * c; m[0] = n[i * 3]; m[2] = n[i * 3 + 2]; n[i * 3] = m[0] * c - m[2] * s; n[i * 3 + 2] = m[0] * s + m[2] * c; } } }
/* ---- all of it, once for each of the six pieces ---- */
#define PW (240 / geo.ux)       /* a piece's width in units */
static void pane(void) { float x = geo.px / geo.ux, y = geo.py, w = t_pan.w / geo.ux, h = PANBOT, e = geo.ww - x - w, u = .5f / t_pan.w, v = .5f / BH; gx_tex(0, &t_pan); gx_mode(M_PIC);
#define P_(x, y, w, h, a, b, c, d) gx_quad(x, y, w, h, 0, a, b, c, d);
  P_(x, y, w, h, 0, 0, 1, h / BH) P_(x + w, y, e, h, 1 - u, 0, 1 - u, h / BH) P_(x, 0, w, y, 0, v, 1, v) P_(x + w, 0, e, y, 1 - u, v, 1 - u, v) if (vid.mode) { P_(x, y + h, w + e, geo.py, u * 9, (h - .5f) / BH, u * 9, (h - .5f) / BH) } }       /* and what is round it goes on as its edge is */
static void ground(u8 r) { u32 c = vid_rgba[DX_GROUND]; (void)r; gx_mode(M_PLAIN); gx_konst(c >> 24, c >> 16, c >> 8, 255); }
static void boardq(void) { float s = SQ / 45, x = BX - L->bx * s, y = BY - L->by * s, w = 704 * s, h = 698 * s; gx_tex(0, &t_board); gx_mode(M_PIC); gx_quad(fx_ + (x - fx_) * zoom, fy_ + (y - fy_) * zoom, w * zoom, h * zoom, 0, 0, 0, 704.f / BW, 698.f / BH); }
static void scene(float X, float Y) { u8 i; float m[12], be = (BOARDEND - X) * geo.ux * 2; int cut_ = be < 0 ? 0 : be > 480 ? 480 : (int)be; gx_ortho(X, Y, PW, 240); gx_use(0); { static const float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}; gx_mtx(0, id); } gx_z(Z_OFF); gx_shut(0);
  ground(0); gx_quad(0, 0, geo.ww, 480, 0, 0, 0, 0, 0); if (cut_) { gx_scissor(0, 0, cut_, 480); boardq(); gx_scissor(0, 0, 480, 480); } pane();
  if (opt.flat) { if (rackon) { float s = RP / 62, t = geo.rh / 59; gx_tex(0, &t_board); gx_mode(M_PIC); gx_quad(RX - 8 * s, RY - 12 * t, 450 * s, 76 * t, 0, 18.f / BW, 692.f / BH, 468.f / BW, 1); } }
  else { if (cut_) { gx_scissor(0, 0, cut_, 480);
  { float x0 = fx_ + (BX - 24 - fx_) * zoom, y0 = fy_ + (BY - 24 - fy_) * zoom; gx_mode(M_DARK); gx_tex(0, &t_s1); gx_konst(0, 0, 0, DARK1); gx_quad(x0, y0, 480 * zoom, 480 * zoom, 0, 0, 0, 1, 1); gx_tex(0, &t_s2); gx_konst(0, 0, 0, DARK2); gx_quad(x0, y0, 480 * zoom, 480 * zoom, 0, 0, 0, 1, 1); }
  /* the board's tiles */
  gx_nrm(1, n_up); light_board(); gx_mode(M_LIT); gx_z(Z_ON); gx_shut(1); gx_use(1); { u16 k; for (k = 0; k < 240; k++) if (cell[k].tile && !cell[k].away) { Tex *t; float x = BX + (k & 15) * SQ, y = BY + (k >> 4) * SQ; if (y + SQ + 5 < Y || y - 12 > Y + 240 || x + SQ + 8 < X || x - 8 > X + PW) continue; t = face(cell[k].tile, cell[k].kind, 0, 0); gx_tex(0, t); mtx_cell(m, x + TS * .5f, y + TS * .5f); gx_mtx(1, m); tone(cell[k].tile, AMB_B); gx_call(m_tile.at, m_tile.n); } }
  gx_scissor(0, 0, 480, 480); }
  if (rackon && Y + 240 > RY0 - 10 && X + PW > RX0 - 10 && X < RX1 + 20) { float w_[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}; w_[3] = RMX; w_[7] = RY; gx_z(Z_OFF); gx_shut(0); gx_use(0); cast(RX0 + 8 * RK, RY0 + 6 * RK, RX1 - RX0 - 4, 56 * RK, vid.light ? 120 : 190); light_rack(); gx_mode(M_LIT); gx_z(Z_ON); gx_use(1); gx_mtx(1, w_); gx_nrm(1, n_up); gx_tex(0, &t_wood); gx_ambient(0x585048FF, 0xFFFFFFFF); gx_call(m_rack.at, m_rack.n);
    /* what the tiles take from the wood behind them: soft, and only on the wood */
    gx_use(0); gx_mode(M_DARK); gx_z(Z_ASK); gx_tex(0, &t_blob); for (i = 0; i < 7; i++) if (place_[i].tile != 255 && !place_[i].away) { gx_konst(0, 0, 0, 150); gx_quad(RX + i * RP - 3 * RK, RY - 9 * RK, geo.rw + 11 * RK, geo.rh + 10 * RK, 31 * RK, 0, 0, 1, 1); }
    gx_use(1); gx_z(Z_ON); gx_shut(1); gx_nrm(1, n_lean); gx_mode(M_LIT); light_rack(); for (i = 0; i < 7; i++) { Tex *t; if (place_[i].tile == 255 || place_[i].away) continue; mtx_slot(m, i);
      if (place_[i].up > 0 && place_[i].flags & 1) { u32 c = vid_rgba[DX_ACCENT]; gx_mtx(1, m); gx_shut(0); gx_mode(M_PLAIN); gx_konst(c >> 24, c >> 16, c >> 8, 255); gx_quad(-21 * RK, -21.5f * RK, 42 * RK, 46 * RK, -1, 0, 0, 0, 0); gx_shut(1); gx_mode(M_LIT); gx_konst(110, 100, 78, 255); }
      t = face(place_[i].tile, place_[i].flags & 2 ? DX_LAST : DX_TILE, 1, signs_ ? SIGN_(i) : 0); gx_tex(0, t); gx_mtx(1, m); tone(place_[i].tile, AMB_R); gx_call(m_big.at, m_big.n); } }
  /* those in the air, nearer than all else; first their shadows, wider and weaker the higher they are */
  { u8 any = 0; for (i = 0; i < 14; i++) if (fl[i].on && (s32)(now_ms() - fl[i].t0) >= 0) { float n[9], s, z, q; V3 a; z = mtx_fly(&fl[i], m, n, &a, &s); gx_use(0); gx_z(Z_OFF); gx_shut(0); q = (fl[i].big ? geo.rw : TS) * s * (1 + z * .004f); cast(a.x - q * .5f + z * .34f + 3, a.y - q * .5f + z * .40f + 3, q, q, (u8)(170 / (1 + z * .016f))); any = 1; }
    if (any) { light_board(); for (i = 0; i < 14; i++) if (fl[i].on && (s32)(now_ms() - fl[i].t0) >= 0) { float n[9], s; V3 a; Tex *t; mtx_fly(&fl[i], m, n, &a, &s); gx_use(1); gx_mtx(1, m); gx_nrm(1, n); gx_mode(M_LIT); gx_z(Z_ON); gx_shut(1); gx_konst(110, 100, 78, 255); t = face(fl[i].tile, fl[i].kind, fl[i].big, 0); gx_tex(0, t); tone(fl[i].tile, AMB_B); if (fl[i].big) gx_call(m_big.at, m_big.n); else gx_call(m_tile.at, m_tile.n); } } } }
  if (carry.on) { float n[9], s, q; V3 a; Tex *t; mtx_carry(m, n, &a, &s); q = geo.rw * s * 1.06f; gx_use(0); gx_z(Z_OFF); gx_shut(0); cast(a.x - q * .5f + 9, a.y - q * .5f + 11, q, q, 120); light_board(); gx_use(1); gx_mtx(1, m); gx_nrm(1, n); gx_mode(M_LIT); gx_z(Z_OFF); gx_shut(1); gx_konst(110, 100, 78, 255); t = face(carry.tile, DX_TILE, 1, 0); gx_tex(0, t); tone(carry.tile, AMB_B); gx_z(Z_ON); { u8 w; (void)w; } gx_call(m_big.at, m_big.n); } }
static void *xfb[3];          /* one is on the screen, one is next, one is drawn */ static u8 back; static u32 t_0;
/* the finished picture, with the pointer and what it lights up, to the television's memory: in two halves, for the chip's is only 640 dots wide */
static void finish(void) { u8 k; gx_vp(368, 480); for (k = 0; k < 2; k++) { float x = k ? 368 : 0; gx_scissor(0, 0, 368, 480); gx_shut(0); gx_z(Z_OFF); gx_use(0); gx_ortho(x, 0, 368, 480); gx_tex(0, &t_big); gx_mode(M_PIC); gx_quad(0, 0, 720, 480, 0, 0, 0, 1, 1);
    if (hov.w) { u32 c = vid_rgba[DX_ACCENT]; gx_mode(M_PLAIN); gx_konst(c >> 24, c >> 16, c >> 8, 44); gx_quad(geo.px + hov.x - BW, geo.py + hov.y, hov.w, hov.h, 0, 0, 0, 0, 0); }
    if (hand.on && !carry.on) { float a = hand.roll, c = COS(a) * .72f, s = sin_(a) * .72f, m[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0}; u8 q; for (q = 0; q < 2; q++) { float d = q ? 0 : 2.5f; m[0] = c * geo.ux; m[1] = -s * geo.ux; m[3] = (hand.x + d - c * 6 + s * 4) * geo.ux; m[4] = s; m[5] = c; m[7] = hand.y + d * 1.3f - s * 6 - c * 4; gx_mtx(2, m); gx_use(2); gx_tex(0, &t_hand); if (q) gx_mode(M_PICA); else { gx_mode(M_DARK); gx_konst(0, 0, 0, 110); } gx_quad(0, 0, 64, 64, 0, 0, 0, 1, 1); } gx_use(0); }
    gx_copyxfb((u8 *)xfb[back] + k * 736, opt.steady, k ? 352 : 368, 1440, 1); } gx_end(); }
static void draw(u8 all) { u8 k; t_0 = count_(); if (all) { if (shadnew && !opt.flat) shadows(); gx_vp(480, 480); for (k = 0; k < 6; k++) { u8 c = k % 3, r = k / 3; gx_scissor(0, 0, 480, 480); scene(c * PW, r * 240); gx_scissor(0, 0, 480, 480); gx_copytex((u8 *)t_big.at + c * 60 * 64 + r * 60 * 180 * 64, 0, 0, 480, 480, TF_RGBA8, 180 * 64, 1, 1); } } finish(); t3_cpu = count_() - t_0; }
/* ---- once a picture ---- */
static u8 sent;
static void camera(u32 t) { float u, e; if (!cam_on) return; u = (s32)(t - cam_t) / 620.f; if (u < 0) u = 0; if (u >= 1 || opt.still) { cam_on = 0; camx = camy = 0; zoom = 1; want_ = 1; return; } e = sin_(u * 3.14159265f); e *= e; camx = cam_x * e; camy = cam_y * e; zoom = 1 + .022f * e; want_ = 1; }
static void look(s16 sq) { if (opt.still || cam_on || opt.flat) return; cam_on = 1; cam_t = now_ms() + 60; fx_ = BX + (sq & 15) * SQ + TS * .5f; fy_ = BY + (sq >> 4) * SQ + TS * .5f; cam_x = (fx_ - MX) * 1.1f; cam_y = (fy_ - MY) * .9f; }
u8 t3_tick(void) { u8 i, any = cam_on; u32 t = now_ms(); if (sent == 1) { if (!gx_idle()) return 1; t3_all = count_() - t_0; if (t3_all > t3_worst) t3_worst = t3_all; t3_n++; vi_show(xfb[back]); { void *s = vi_shown; u8 k = back; for (i = 0; i < 3; i++) if (i != back && xfb[i] != s) k = i; back = k; } sent = 0; }
  if (!opt.flat) { for (i = 0; i < 14; i++) if (fl[i].on) { any = 1; want_ = 1; if ((s32)(t - fl[i].t0) >= fl[i].dur) land(&fl[i]); } for (i = 0; i < 7; i++) { float to = place_[i].flags & 1 && place_[i].tile != 255 ? 1 : 0, *u = &place_[i].up; if (*u != to) { if (!SLOWLY) *u = to; else if (*u < to) { *u += .17f; if (*u > to) *u = to; } else { *u -= .17f; if (*u < to) *u = to; } want_ = 1; any = 1; } } camera(t); }
  if (carry.on) { static float x0; float v = (carry.x - x0) * .03f; x0 = carry.x; v = v > .4f ? .4f : v < -.4f ? -.4f : v; if (v - carry.lean > .004f || carry.lean - v > .004f) { carry.lean += (v - carry.lean) * .25f; want_ = 1; } if (carry.up < 14) { carry.up += 5; want_ = 1; } any = 1; }
  if (want_ || over_) { extern void vid_new(void); u8 w = want_; want_ = over_ = 0; if (w) vid_new(); draw(w); sent = 1; any = 1; } return any; }
void t3_wanted(void) { want_ = 1; }
/* a tile that has just been let go falls from where it was, not from the rack */
static u8 carried(u8 t, u8 board) { u8 a = t & 0x80 ? 0 : t; return !carry.on && carry.fresh && now_ms() - carry.t < 250 && carry.tile == a && (carry.fresh & (board ? 1 : 2)); } static V3 carry_at(void) { V3 p; p.x = carry.x; p.y = carry.y + LOWER; p.z = carry.up; return p; }
void t3_drag(u8 on, u8 tile, u8 slot_, u8 sq_) { if (on) { u8 a = tile & 0x80 ? 0 : tile; if (!carry.on || carry.tile != a) { carry.tile = a; carry.up = 4; carry.lean = 0; want_ = 1; } carry.on = 1; carry.fresh = 0; if (carry.x != hand.x || carry.y != hand.y) { carry.x = hand.x; carry.y = hand.y; want_ = 1; } } else if (carry.on) { carry.on = 0; carry.fresh = 3; carry.t = now_ms(); { float r = nearrack(carry.x, carry.y); carry.size = TS / geo.rw * (1 - r) + r; } want_ = 1; } }
void t3_pointer(u8 on, float x, float y, float roll) { if (on == hand.on && (!on || (x == hand.x && y == hand.y && roll == hand.roll))) return; hand.on = on; hand.x = x; hand.y = y; hand.roll = roll; over_ = 1; if (carry.on && (carry.x != x || carry.y != y)) { carry.x = x; carry.y = y; want_ = 1; } }
void t3_hover(s16 x, s16 y, s16 w, s16 h) { if (hov.x == x && hov.y == y && hov.w == w && hov.h == h) return; hov.x = x; hov.y = y; hov.w = w; hov.h = h; over_ = 1; }
/* a place on the picture as the canvas has it: the panel, the rack, or the board, whose squares go on beyond its edge */
void t3_canvas(float x, float y, s16 *cx, s16 *cy) { float d = x * geo.ux - geo.px, e = y - geo.py; if (d >= 0 && e < PANBOT) { *cx = BW + (d < t_pan.w - 1 ? (s16)d : t_pan.w - 1); *cy = e < 0 ? 0 : (s16)e; return; } if (y > RY - 5 * RK && x > RX - 14 * RK && x < RX1 + 4) { float a = (x - RX) * 62 / RP, b = (y - RY) * 59 / geo.rh; *cx = L->rx + (s16)flo(a); *cy = L->ry + (s16)(b < 0 ? 0 : b > 60 ? 60 : b); return; }
  { s32 a = L->bx + (s32)flo((x - BX) * 45 / SQ), b = L->by + (s32)flo((y - BY) * 45 / SQ); *cx = a < 0 ? 0 : a > BW - 1 ? BW - 1 : a; *cy = b < 0 ? 0 : b > L->ry - 4 ? L->ry - 4 : b; } }
void t3_set(u8 i, u8 tile, u8 kind) { u8 k, was = cell[i].tile; if (was == tile && cell[i].kind == kind) return; if (was != tile) { cancel(i, 255); shadnew = 1; } want_ = 1; if (SLOWLY && was != tile) {
    if (!tile && cell[i].kind == DX_PLACED && ngone < 7) { gone[ngone].tile = was & 0x80 ? 0 : was; gone[ngone++].cell = i; }
    else if (!was && kind == DX_PLACED) { for (k = 0; k < np && psq[k] != i; k++) ; if (k < np) fly(tile, DX_TILE, i, 255, carried(tile, 1) ? carry_at() : slot_at(pslot[k], held == pslot[k]), carried(tile, 1) ? carry.size : 1, 0, carried(tile, 1) ? 90 : 190, carried(tile, 1) ? 0 : 46, 1); }
    else if (!was && kind == DX_LAST) { V3 a = cell_at(i); u32 t = now_ms(); if (t - dropt > 60) { drops = 0; look(i); } dropt = t; a.z = 130; fly(tile, kind, i, 255, a, 1, drops++ * 60, 240, 0, 0); } }
  cell[i].tile = tile; cell[i].kind = kind; }
void t3_rack(const u16 *w, u8 held_, u8 marked, u8 chord_) { u8 i, j, was[7], from[7], n = 0; want_ = 1; for (i = 0; i < 7; i++) { was[i] = place_[i].tile; from[i] = 255; }
  for (i = 0; i < 7; i++) if ((u8)w[i] != was[i]) { cancel(255, i); n++; }
  if (SLOWLY && n) for (i = 0; i < 7; i++) { u8 t = (u8)w[i]; if (t == was[i] || t == 255) continue; for (j = 0; j < ngone && gone[j].tile != t; j++) ; if (j < ngone) { V3 a = cell_at(gone[j].cell); gone[j].tile = 254; place_[i].tile = t; if (carried(t, 0)) fly(t, DX_TILE, 255, i, carry_at(), carry.size, 0, 130, 0, 1); else fly(t, DX_TILE, 255, i, a, TS / geo.rw, 0, 190, 46, 1); continue; } if (carried(t, 0)) { place_[i].tile = t; fly(t, DX_TILE, 255, i, carry_at(), carry.size, 0, 130, 0, 1); continue; }
      for (j = 0; j < 7 && !(was[j] == t && (u8)w[j] != t); j++) ; if (j < 7) { was[j] = 253; fly(t, DX_TILE, 255, i, slot_at(j, 0), 1, 0, 220, i < j ? 30 : 14, 1); } else { V3 a = slot_at(i, 0); a.z = 110; a.y -= 1; fly(t, DX_TILE, 255, i, a, 1, i * 45, 240, 0, 1); } }
  ngone = 0; for (i = 0; i < 7; i++) { place_[i].tile = (u8)w[i]; place_[i].flags = (held_ == i) | (marked >> i & 1) << 1; } signs_ = chord_; if (side != P_TITLE) quiet = 0; (void)from; }
void t3_clear(void) { u8 i; for (i = 0; i < 14; i++) fl[i].on = 0; memset(cell, 0, sizeof cell); for (i = 0; i < 7; i++) { place_[i].tile = 255; place_[i].away = 0; place_[i].up = 0; } ngone = 0; quiet = 1; want_ = shadnew = 1; cam_on = 0; camx = camy = 0; zoom = 1; }
void t3_show_rack(u8 on) { if (on && !rackon) quiet = 0; if (on != rackon) want_ = 1; rackon = on; }
/* the shape of the television. The models are made for it, in a room of memory that is taken once */
void t3_shape(u8 full) { static u32 mark; static u8 was = 255; gx_wait(); if (was == full) return; was = full; if (full) { geo.ux = 1.1f; geo.sq = 25; geo.bx = 40; geo.by = 36; geo.rk = 1; geo.rx = 88.5f; geo.ry = 419; geo.px = 464; geo.py = 20; } else { geo.ux = 23 / 28.f; geo.sq = 28; geo.bx = 40 / geo.ux; geo.by = 34; geo.rk = 1.17f; geo.px = 394; geo.py = 20; geo.ry = 403; geo.rx = 394 / geo.ux + 14.2f; } geo.ww = 720 / geo.ux; geo.rp = 40 * geo.rk; geo.rw = 38 * geo.rk; geo.rh = 39 * geo.rk; t_pan.w = full ? 228 : 292;
  { u32 end = room_mark(); if (mark) { room_back(mark); } mark = room_mark(); tile_make(&m_tile, TS, TS, TALL, TS, TS, 2.2f * BK); tile_make(&m_big, geo.rw, geo.rh, RTALL, geo.rw * 60 / 58, geo.rh * 60 / 59, 3 * RK); rack_make(); if (end > room_mark()) room_back(end); } fx_ = MX; fy_ = MY; want_ = shadnew = 1; }
void t3_init(void) { u8 i; gx_init(); for (i = 0; i < 3; i++) { u32 k; xfb[i] = room(720 * 480 * 2); for (k = 0; k < 720 * 480 / 2; k++) ((u32 *)xfb[i])[k] = 0x10801080; cache_out(xfb[i], 720 * 480 * 2); } t_board.at = room(BW * BH * 4); t_board.w = BW; t_board.h = BH; t_board.fmt = TF_RGBA8; t_board.linear = 1; t_pan.at = room(292 * BH * 4); t_pan.w = 292; t_pan.h = BH; t_pan.fmt = TF_RGBA8; t_big.at = room(720 * 480 * 4); t_big.w = 720; t_big.h = 480; t_big.fmt = TF_RGBA8; t_s1.w = t_s2.w = t_s1.h = t_s2.h = 240; t_s1.fmt = t_s2.fmt = TF_I8; t_s1.linear = t_s2.linear = 1; t_s1.at = room(240 * 240); t_s2.at = room(240 * 240); txmem = room(NTEX * FTEX); textures(); L = &layouts[0]; vi_start(xfb[1], 480, tv_prog); back = 0; gx_wait(); gx_end(); gx_wait(); }
