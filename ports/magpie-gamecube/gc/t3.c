/* Tiles and rack as models on the drawing chip, with its depth buffer and its lights, over the flat picture of video_gc.c.
   Places are dots of the 600 x 440 picture, height toward the eye, a unit a dot. The view is a slanting one without a vanishing point: every model has its own matrix, which says where a dot of its face, and a unit of its
   height, come to lie on the screen; so a tile that rests has its letter dot for dot on the screen, as sharp as in the flat picture, and still shows its sides as if the eye hung over the board, somewhat toward the player.
   The picture is drawn four times as large, in four pieces, and the chip's copier makes one dot of each four: smooth edges, and what lies dot for dot stays as it is. See DESIGN.md, Models */
#include <string.h>
#include "hw.h"
#include "gx.h"
#include "app.h"
#include "../screen/vid.h"
#include "../dxtiles/dxtiles.h"
#include "t3.h"
#define DZ (&dx_size[0])
#define L vid.l
#define TALL 9                  /* a tile's height on the board, dots */
#define RTALL 11                /* and on the rack, where it is larger */
#define FAR_ 1300.f             /* how high the eye is over the board, */
#define DOWN_ 900.f             /* and how far below the board's middle */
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
  float zz[5] = {0, tall * .16f, tall - bev, tall - bev * .42f, 0}; u8 k, i; float r = w > 30 ? 4.f : 3.f, x, y, nx, ny; zz[4] = tall; begin_(l, 8192);
  for (k = 0; k < 5; k++) { l8(0x98); l16((RIN + 1) * 2); for (i = 0; i <= RIN; i++) { s8 j; for (j = 1; j >= 0; j--) { const float *a = at[k + j]; float z = k + j == 1 ? zz[1] : k + j == 3 ? tall - bev * .52f : k + j == 4 ? tall - bev * .13f : k + j == 5 ? tall : k + j == 0 ? 0 : tall - bev; ringp(w, h, r, a[0] * bev, i, &x, &y, &nx, &ny); vert(x, y, z, nx, ny, a[2], (x + w * .5f) / tw, (y + h * .5f) / th); } } }
  l8(0xA0); l16(RIN + 2); vert(0, 0, tall, 0, 0, 1, w * .5f / tw, h * .5f / th); for (i = 0; i <= RIN; i++) { ringp(w, h, r, bev, i, &x, &y, &nx, &ny); vert(x, y, tall, nx, ny, 7, (x + w * .5f) / tw, (y + h * .5f) / th); } end_(l); }
/* ---- the rack: its outline from the side, drawn along its length. Each point: down the screen from the rack's upper edge, depth, and which way it looks (down the screen, up) ---- */
#define RX0 (L->rx - 12)
#define RX1 (L->rx + 6 * L->rp + L->rw + 12)
#define RY0 (L->ry - 9)
typedef struct { float y, z, ny, nz; } Pt;
static const Pt outline[] = {{-8, 20, -.95f, .2f}, {-7.6f, 25, -.8f, .5f}, {-6.4f, 28, -.4f, .9f}, {-4.8f, 29, .1f, 1}, {-3.2f, 28.4f, .5f, .8f}, {-2, 27, .8f, .55f}, {4, 22, .8f, .55f}, {33, -2, .8f, .55f}, {34, -3, -.2f, .9f}, {35, 12, -.9f, .4f}, {35.6f, 17, -.75f, .65f}, {36.8f, 20, -.35f, .93f}, {38.6f, 21, .15f, 1}, {41, 20, .5f, .84f}, {44, 16, .78f, .58f}, {47, 9, .95f, .25f}, {48.5f, 0, 1, -.1f}};
#define NOUT (sizeof outline / sizeof outline[0])
static void rack_make(void) { static const float ex[6] = {0, .7f, 2.4f, 2.4f, .7f, 0}, el[6] = {-1.4f, -.7f, 0, 0, .7f, 1.4f}; u8 s, i; begin_(&m_rack, 8192); for (s = 0; s < 5; s++) { l8(0x98); l16(NOUT * 2); for (i = 0; i < NOUT; i++) { u8 j; for (j = 0; j < 2; j++) { u8 k = s + j; const Pt *p = &outline[i]; float e = k < 3 ? ex[k] : -ex[k], sh = 1 - (2.4f - ex[k]) * .06f, x = (k < 3 ? RX0 : RX1) + e, y = L->ry + 18 + (p->y - 18) * sh + (2.4f - ex[k]) * .4f; vert(x - 200, y - 420, p->z, el[k], p->ny, p->nz, (x - RX0) * .0068f, (p->y - p->z * .8f + 30) * .012f); } } } end_(&m_rack); }
/* ---- textures ---- */
static u8 *pict; static Tex t_pict, t_wood, t_blob, t_s1, t_s2, t_big;       /* the flat picture; wood; a soft round-edged spot; the board's two shadows; the four times as large picture, made small */
static void put32(u8 *base, u16 stride4, int x, int y, u32 c) { u8 *b = base + ((y >> 2) * stride4 + (x >> 2)) * 64 + ((y & 3) * 4 + (x & 3)) * 2; b[0] = c; b[1] = c >> 24; b[32] = c >> 16; b[33] = c >> 8; }      /* 4 x 4 dots: first all A and R, then all G and B */
static u32 mul(u32 c, u32 m) { u32 r = (c >> 24) * m >> 8, g = (c >> 16 & 255) * m >> 8, b = (c >> 8 & 255) * m >> 8; if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255; return r << 24 | g << 16 | b << 8 | 255; }
static u32 lift_(u32 c, u32 a) { u32 r = c >> 24, g = c >> 16 & 255, b = c >> 8 & 255; r += (255 - r) * a >> 8; g += (255 - g) * a >> 8; b += (255 - b) * a >> 8; return r << 24 | g << 16 | b << 8 | 255; }
/* the squares lie a little deeper than the lines between them: their upper and left edge is in the shade, the lower and right one catches light; and the lamp over the board is brighter at its upper left */
static u32 relief(int x, int y, u32 c) { int X = x - L->bx, Y = y - L->by, r, q, a, b, e; u32 m; if (X < 0 || Y < 0 || X >= 375 || Y >= 375) return c; q = X / 25; r = Y / 25; a = X - q * 25; b = Y - r * 25; m = 272 - ((X + Y) * 34 >> 9) / 1; if (a > 23 || b > 23) return mul(c, m); if (tarrow && (r << 4 | q) == cur && side == P_HIST) return c; e = a < b ? a : b; if (!e) return mul(c, m * SINK1 >> 8); if (e == 1) return mul(c, m * SINK2 >> 8); if (a == 23 || b == 23) return lift_(mul(c, m), RIM); return mul(c, m); }
void t3_dots(s16 x0, s16 y0, s16 x1, s16 y1) { s16 x, y; u8 i, j; x0 &= ~3; y0 &= ~3; for (y = y0; y < y1; y += 4) { u8 *o = pict + ((y >> 2) * 150 + (x0 >> 2)) * 64, *o0 = o; for (x = x0; x < x1; x += 4, o += 64) { const u8 *p = vid_ram + y * 600 + x; u8 flat = opt.flat || x >= 400 || y + 3 < L->by || y >= L->by + 375; for (j = 0; j < 4; j++, p += 600) for (i = 0; i < 4; i++) { u32 c = vid_rgba[p[i]]; u8 k = (j * 4 + i) * 2; if (!flat) c = relief(x + i, y + j, c); o[k] = 255; o[k + 1] = c >> 24; o[k + 32] = c >> 16; o[k + 33] = c >> 8; } } cache_out(o0, o - o0); } }
#define NTEX 80
#define FTEX (40 * 40 * 4)
static struct { u16 key; u32 used; } tx[NTEX]; static u8 *txmem; static u32 txuse;
static const u16 signs[11][13] = {
#include "signs.h"
};
/* a button's sign on the lower left of a tile whose picture is at a, h dots high. Colors: video_gc.c */
static const u8 signcol[11] = {2, 3, 4, 4, 6, 6, 6, 6, 5, 4, 4};
static void stamp(u8 *a, u16 stride, int h, u8 sign) { int x, y; for (y = 0; y < 13; y++) for (x = 0; x < 13; x++) if (signs[sign - 1][y] >> (15 - x) & 1) a[(y + h - 15) * stride + x + 2] = signcol[sign - 1] + 6; }
#define SIGN_(i) ("\7\5\6\10\2\1\3"[i])        /* C left, up, down, right, B, A, X: signs' numbers, from 1 */
void t3_stamp(u8 *a, u16 stride, u8 h, u8 i, u8 c) { stamp(a, stride, h, SIGN_(i)); }           /* for the flat rack */
static Tex *face(u8 tile, u8 kind, u8 rk, u8 sign) { static Tex o; u16 key = tile | (u16)kind << 8 | rk << 11 | (u16)sign << 12; u8 i, k = 0, *p; static u8 t[56 * 64]; const DxSize *z = DZ; o.fmt = TF_RGBA8; o.wrap = 0; o.w = rk ? 40 : 24; o.h = rk ? 40 : 24;
  for (i = 0; i < NTEX; i++) { if (tx[i].used && tx[i].key == key) { tx[i].used = ++txuse; o.at = txmem + i * FTEX; return &o; } if (tx[i].used < tx[k].used) k = i; }
  tx[k].key = key; tx[k].used = ++txuse; p = o.at = txmem + k * FTEX; { u8 *a = t + 8 * 56 + 8; int w = rk ? z->rw : z->sq, h = rk ? z->rh : z->sq, x, y; u8 q = dx_opt, g; u32 c; dx_opt &= ~DX_RAISED; if (rk) dx_rack(a, 56, z, tile, kind == DX_LAST ? DX_MARKED : 0); else dx_tile(a, 56, z, tile, kind, 0); dx_opt = q; g = a[(h >> 1) * 56 + 1];
    for (y = 0; y < h; y++) for (x = 0; x < 6; x++) { u8 *q_ = a + y * 56; if (x + y < 6 || x + h - 1 - y < 6) q_[x] = q_[w - 1 - x] = g; }         /* square corners: the model has its own */
    if (sign) stamp(a, 56, h, sign);
    for (y = 0; y < o.h; y++) for (x = 0; x < o.w; x++) { c = vid_rgba[a[(y < h ? y : h - 1) * 56 + (x < w ? x : w - 1)]]; put32(p, o.w / 4, x, y, c); } cache_out(p, FTEX); } return &o; }
void t3_colors(void) { u16 i; if (txmem) gx_wait(); for (i = 0; i < NTEX; i++) tx[i].used = 0; want_ = 1; }
static u32 rnd_; static u32 rn(void) { rnd_ = rnd_ * 1664525 + 1013904223; return rnd_ >> 8; }
static float noise(int x, int y, int px, int py) { u32 h; x = (x % px + px) % px; y = (y % py + py) % py; h = (x * 73856093u) ^ (y * 19349663u); h = (h ^ h >> 13) * 1274126177u; return (h >> 16 & 1023) / 1023.f; }
static float smooth_(float x, float y, int px, int py) { float fx = flo(x), fy = flo(y), a = x - fx, b = y - fy, p, q; int X = (int)fx, Y = (int)fy; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); p = noise(X, Y, px, py) * (1 - a) + noise(X + 1, Y, px, py) * a; q = noise(X, Y + 1, px, py) * (1 - a) + noise(X + 1, Y + 1, px, py) * a; return p * (1 - b) + q * b; }
static void textures(void) { int x, y; u8 *p; t_wood.w = 256; t_wood.h = 64; t_wood.fmt = TF_RGBA8; t_wood.wrap = 1; t_wood.linear = 1; p = t_wood.at = room(256 * 64 * 4);
  for (y = 0; y < 64; y++) for (x = 0; x < 256; x++) { float w = smooth_(x / 64.f, y / 8.f, 4, 8), ring = y / 64.f * 7 + w * 1.7f, g, f; g = ring - flo(ring); g = g < .75f ? g / .75f : (1 - g) / .25f; f = smooth_(x / 16.f, y, 16, 64) * .6f + smooth_(x / 4.f, y, 64, 64) * .4f; g = .74f + .2f * g + .22f * (f - .5f); { float r = 172 * g, gr = 104 * g * (.96f + .04f * g), b = 58 * g * .96f; put32(p, 64, x, y, (u32)r << 24 | (u32)gr << 16 | (u32)b << 8 | 255); } } cache_out(p, 256 * 64 * 4);
  t_blob.w = t_blob.h = 32; t_blob.fmt = TF_I8; t_blob.linear = 1; p = t_blob.at = room(1024); for (y = 0; y < 32; y++) for (x = 0; x < 32; x++) { float a = (x < 16 ? x : 31 - x) / 9.f, b = (y < 16 ? y : 31 - y) / 9.f; a = a > 1 ? 1 : a * a * (3 - 2 * a); b = b > 1 ? 1 : b * b * (3 - 2 * b); p[((y >> 2) * 4 + (x >> 3)) * 32 + (y & 3) * 8 + (x & 7)] = (u8)(255 * a * b); } cache_out(p, 1024); }
/* ---- light and the eye ---- */
static float camx, camy, zoom = 1, fx_, fy_;            /* where the eye has moved to, how much larger the board is, and round which point */
static void light_board(void) { gx_light(0, -.42f, -.52f, .744f, 0, 0, 1, 0xA8ABB0FF, 1, 0, 0, 1, 0, 0); gx_light(1, -.68f, -.73f, .06f, -.68f, -.73f, .06f, 0xFFFFFFFF, 0, 1, 0, 1, 0, 0); gx_light(2, -.42f, -.52f, .744f, -.225f, -.279f, .934f, 0xFFFFFFFF, 0, 0, 1, 18, 0, -17); gx_konst(110, 100, 78, 255); }
static void light_rack(void) { gx_light(0, -.30f, .10f, .95f, 0, 0, 1, 0xFFFFFFFF, 1, 0, 0, 1, 0, 0); gx_light(1, -.55f, -.80f, .25f, -.55f, -.80f, .25f, 0xFFFFFFFF, 0, 1, 0, 1, 0, 0); gx_light(2, -.30f, .1f, .95f, -.17f, .35f, .92f, 0xFFFFFFFF, 0, 0, 1, 14, 0, -13); gx_konst(110, 100, 78, 255); }
/* the light all round, warm where the lamp does not reach, and the lamp's own; no two tiles are quite the same */
static void tone(u8 tile, u32 amb) { u32 k = 255 - (tile * 5 % 7) * 2; gx_ambient(amb, k << 24 | (k - (tile % 3)) << 16 | (k - (tile % 4)) << 8 | 255); }
#define AMB_B 0x857A6AFF
#define AMB_R 0x706452FF
/* a tile on a square: at (cx, cy), the middle of the square. m: 1 while the eye moves, else the face lies on whole dots */
static void mtx_cell(float *o, float cx, float cy) { float sx = (cx - 203.5f - camx) / FAR_, sy = (203.5f + DOWN_ + camy - cy) / FAR_, X = EDGE + cx, Y = EDGE + cy, ox = sx * TALL, oy = -sy * TALL; if (zoom == 1 && !camx && !camy) { ox = flo(ox + .5f); oy = flo(oy + .5f); } sx = ox / TALL; sy = oy / TALL; X = fx_ + (X - fx_) * zoom; Y = fy_ + (Y - fy_) * zoom; o[0] = zoom; o[1] = 0; o[2] = sx * zoom; o[3] = X; o[4] = 0; o[5] = zoom; o[6] = sy * zoom; o[7] = Y; o[8] = 0; o[9] = 0; o[10] = 1; o[11] = 0; }
static const float n_up[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, n_lean[9] = {1, 0, 0, 0, .5f, .866f, 0, -.866f, .5f};
/* a tile on the rack leans back by 60 degrees: down its face is down the screen, dot for dot, and what lies behind the face shows above it */
#define RACKZ 38
static void mtx_slot(float *o, u8 i) { float cx = L->rx + i * L->rp + L->rw * .5f, sx = (cx - (RX0 + RX1) * .5f) / 520, ox = sx * RTALL, up = place_[i].up; o[0] = 1; o[1] = 0; o[2] = sx; o[3] = EDGE + cx - ox; o[4] = 0; o[5] = 1; o[6] = .5f; o[7] = EDGE + L->ry + L->rh * .5f - .5f * RTALL - 6 * up; o[8] = 0; o[9] = -.8f; o[10] = .5f; o[11] = RACKZ - .8f * L->rh * .5f - .5f * RTALL + 6 * up; }
/* ---- shadows of the tiles that lie: their outlines, moved away from the lamp, made small and soft ---- */
static u8 tiled(s16 r, s16 c) { return r >= 0 && c >= 0 && r < 15 && c < 15 && cell[r << 4 | c].tile != 0 && !cell[r << 4 | c].away; }
static void shadows(void) { u8 k, i, j; Tex a; shadnew = 0; gx_z(Z_OFF); gx_scissor(0, 0, 640, 480); gx_ortho(0, 0, 640, 480); for (k = 0; k < 2; k++) { Tex *o = k ? &t_s2 : &t_s1; float d = k ? 5.5f : 1.5f, g = k ? 1.5f : 1; gx_mode(M_PLAIN); gx_konst(255, 255, 255, 255); for (i = 0; i < 225; i++) { u8 r = i / 15, c = i % 15; if (tiled(r, c)) gx_quad(L->bx + c * 25 + d - (tiled(r, c - 1) ? 1.5f : 0), L->by + r * 25 + d - (tiled(r - 1, c) ? 1.5f : 0), 24 + (tiled(r, c - 1) ? 1.5f : 0), 24 + (tiled(r - 1, c) ? 1.5f : 0), 0, 0, 0, 0, 0); }
    gx_copytex(o->at, 0, 0, 400, 408, CTF_R8, 200 / 8 * 32, 1, 1);
    for (j = 0; j < (k ? 3 : 1); j++) { float q = j == 2 ? 1.2f : j ? 1.5f : g; gx_tex(0, o); gx_mode(M_ADD); gx_konst(64, 64, 64, 255); for (i = 0; i < 4; i++) gx_quad(0, 0, 200, 204, 0, (i & 1 ? q : -q) / 200, (i & 2 ? q : -q) / 204, 1 + (i & 1 ? q : -q) / 200, 1 + (i & 2 ? q : -q) / 204); gx_copytex(o->at, 0, 0, 200, 204, CTF_R8, 200 / 8 * 32, 0, 1); } } (void)a; }
/* a soft spot under something */
static void cast(float x, float y, float w, float h, u8 a) { gx_tex(0, &t_blob); gx_mode(M_DARK); gx_konst(0, 0, 0, a); gx_quad(EDGE + x - w * .16f, EDGE + y - h * .16f, w * 1.32f, h * 1.32f, 0, 0, 0, 1, 1); }
/* ---- tiles on their way: from the rack to the board and back, from above for MAGPIE's play and for new tiles, from place to place when the rack is mixed. Nothing waits for them: the game goes on, and they are where they
   belong at once if it wants something else there ---- */
typedef struct { u8 on, tile, kind, cell, slot, big; u32 t0; u16 dur; V3 a, b; float sa, sb, high; } Flight; static Flight fl[14]; static u8 quiet; static struct { u8 tile, cell; } gone[7]; static u8 ngone; static u8 drops; static u32 dropt;
static V3 cell_at(u8 i) { V3 p; p.x = L->bx + (i & 15) * 25 + 12; p.y = L->by + (i >> 4) * 25 + 12; p.z = 0; return p; }
static V3 slot_at(u8 i, u8 up) { V3 p; p.x = L->rx + i * L->rp + L->rw * .5f; p.y = L->ry + L->rh * .5f - (up ? 6 : 0); p.z = 0; return p; }
#define SLOWLY (side == P_HIST && viewn == 255 && !quiet)
static u32 cam_t; static float cam_x, cam_y; static u8 cam_on;
static void land(Flight *f) { if (!f->on) return; f->on = 0; if (f->cell != 255) { cell[f->cell].away = 0; shadnew = 1; } if (f->slot != 255) place_[f->slot].away = 0; want_ = 1; }
static void cancel(u8 c, u8 sl) { u8 i; for (i = 0; i < 14; i++) if (fl[i].on && ((c != 255 && fl[i].cell == c) || (sl != 255 && fl[i].slot == sl))) land(&fl[i]); }
static Flight *fly(u8 tile, u8 kind, u8 c, u8 sl, V3 a, float sa, u16 wait, u16 dur, float high, u8 big) { u8 i; Flight *f; for (i = 0; i < 14 && fl[i].on; i++) ; if (i == 14) return 0; f = &fl[i]; f->on = 1; f->tile = tile; f->kind = kind; f->cell = c; f->slot = sl; f->big = big; f->t0 = now_ms() + wait; f->dur = dur; f->high = high; f->a = a; f->sa = sa; if (c != 255) { f->b = cell_at(c); f->sb = big ? 24 / 38.f : 1; cell[c].away = 1; } else { f->b = slot_at(sl, 0); f->sb = big ? 1 : 38 / 24.f; place_[sl].away = 1; } return f; }
/* where one is now, as a matrix for its model and one for its light; returns how high it is */
static float mtx_fly(const Flight *f, float *o, float *n, V3 *at, float *size) { s32 t = (s32)(now_ms() - f->t0); float u = t <= 0 ? 0 : t >= f->dur ? 1 : (float)t / f->dur, e = u * u * (3 - 2 * u), v = 1 - e, w, ax, ay, s, r, cx, cy, sx, sy, ca, sa, cb, sb, h = f->big ? RTALL : TALL, X, Y, z; if (f->cell != 255 && f->a.x == f->b.x && f->a.y == f->b.y) e = u * u, v = 1 - e;
  X = f->a.x * v + f->b.x * e; Y = f->a.y * v + f->b.y * e; z = f->a.z * v + f->b.z * e + f->high * 4 * u * (1 - u); s = (f->sa * v + f->sb * e) * FAR_ / (FAR_ - 1.6f * z); w = 4 * u * (1 - u); if (f->a.x == f->b.x && f->a.y == f->b.y) { ax = .5f * v; ay = ((f->tile * 7 + f->cell) % 5 - 2) * .14f * v; } else { ax = -.42f * w; ay = (f->b.x > f->a.x ? .38f : -.38f) * w; }
  r = (Y - 380) / 36; r = r < 0 ? 0 : r > 1 ? 1 : r; sx = (X - 203.5f) / FAR_ * (1 - r) + (X - (RX0 + RX1) * .5f) / 520 * r; sy = -(203.5f + DOWN_ - Y) / FAR_ * (1 - r) + .5f * r; ca = COS(ax); sa = sin_(ax); cb = COS(ay); sb = sin_(ay); cx = EDGE + X + z * sx; cy = EDGE + Y - z * .69f - r * .5f * h * s;
  { /* turned round its middle, then seen aslant */ float R[9] = {cb, sa * sb, ca * sb, 0, ca, -sa, -sb, sa * cb, ca * cb}; u8 i; for (i = 0; i < 9; i++) n[i] = R[i]; for (i = 0; i < 3; i++) { o[i] = s * (R[i] + R[6 + i] * sx); o[4 + i] = s * (R[3 + i] + R[6 + i] * sy); o[8 + i] = s * R[6 + i]; } o[3] = cx - o[2] * h * .5f + s * sx * h * .5f; o[7] = cy - o[6] * h * .5f + s * sy * h * .5f; o[11] = 60 + z + h * .5f - o[10] * h * .5f; }
  at->x = X; at->y = Y; at->z = z; *size = s; return z; }
/* ---- all of it, once for each of the four pieces ---- */
static u8 seen_(float y0, float y1, float Y) { return y1 > Y - 2 && y0 < Y + 242; }
#define UNDER gx_quad(EDGE + 400, EDGE + 440, 220, 20, 0, 599.5f / 600, 439.5f / 440, 599.5f / 600, 439.5f / 440); gx_quad(0, EDGE + 440, EDGE + 400, 20, 0, .5f / 600, 439.5f / 440, .5f / 600, 439.5f / 440);     /* below the picture: a text's last line must not go on there */
static void scene(float X, float Y) { u8 i; float m[12]; gx_ortho(X, Y, 320, 240); gx_use(0); { static const float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}; gx_mtx(0, id); } gx_z(Z_OFF); gx_shut(0);
  /* what is round the picture goes on as its edge is */
  { float w = 600, h = 440; gx_tex(0, &t_pict); gx_mode(M_PIC); gx_quad(0, 0, 640, 480, 0, -20 / w, -20 / h, 620 / w, 460 / h); UNDER
    if (zoom != 1) { gx_scissor((int)((-X) * 2 > 0 ? (-X) * 2 : 0), 0, X > 0 ? (EDGE + 400 - 320) * 2 : 640, 480); t_pict.linear = 1; gx_tex(0, &t_pict); gx_quad(fx_ + (EDGE - fx_) * zoom, fy_ + (EDGE - fy_) * zoom, 400 * zoom, 440 * zoom, 0, 0, 0, 400 / w, 1); t_pict.linear = 0; } }
  if (opt.flat) return; if (X > 400) return;
  { float x0 = fx_ + (EDGE - fx_) * zoom, y0 = fy_ + (EDGE - fy_) * zoom; gx_scissor(0, 0, X > 0 ? (EDGE + 400 - 320) * 2 : 640, 480); gx_mode(M_DARK); gx_tex(0, &t_s1); gx_konst(0, 0, 0, DARK1); gx_quad(x0, y0, 400 * zoom, 408 * zoom, 0, 0, 0, 1, 1); gx_tex(0, &t_s2); gx_konst(0, 0, 0, DARK2); gx_quad(x0, y0, 400 * zoom, 408 * zoom, 0, 0, 0, 1, 1); }
  /* the board's tiles */
  gx_nrm(1, n_up); light_board(); gx_mode(M_LIT); gx_z(Z_ON); gx_shut(1); gx_use(1); { u16 k; for (k = 0; k < 240; k++) if (cell[k].tile && !cell[k].away) { Tex *t; if (!seen_(EDGE + L->by + (k >> 4) * 25 - 12, EDGE + L->by + (k >> 4) * 25 + 30, Y)) continue; { int x = EDGE + L->bx + (k & 15) * 25; if (x + 34 < X || x - 8 > X + 320) continue; } t = face(cell[k].tile, cell[k].kind, 0, 0); t->linear = zoom != 1 || camx || camy; gx_tex(0, t); mtx_cell(m, L->bx + (k & 15) * 25 + 12, L->by + (k >> 4) * 25 + 12); gx_mtx(1, m); tone(cell[k].tile, AMB_B); gx_call(m_tile.at, m_tile.n); } }
  gx_scissor(0, 0, X > 0 ? (EDGE + 400 - 320) * 2 : 640, 480);
  if (rackon && Y > 100) { static const float w_[12] = {1, 0, 0, EDGE + 200, 0, 1, 0, EDGE + 420, 0, 0, 1, 0}; gx_z(Z_OFF); gx_use(0); cast(RX0 + 8, RY0 + 6, RX1 - RX0 - 4, 56, vid.light ? 120 : 190); light_rack(); gx_mode(M_LIT); gx_z(Z_ON); gx_use(1); gx_mtx(1, w_); gx_nrm(1, n_up); gx_shut(0); gx_tex(0, &t_wood); gx_ambient(0x585048FF, 0xFFFFFFFF); gx_call(m_rack.at, m_rack.n);
    /* what the tiles take from the wood behind them: soft, and only on the wood */
    gx_use(0); gx_mode(M_DARK); gx_z(Z_ASK); gx_tex(0, &t_blob); for (i = 0; i < 7; i++) if (place_[i].tile != 255 && !place_[i].away) { float x = EDGE + L->rx + i * L->rp - 3, y = EDGE + L->ry - 9; gx_konst(0, 0, 0, 150); gx_quad(x, y, L->rw + 11, L->rh + 10, 31, 0, 0, 1, 1); }
    gx_use(1); gx_z(Z_ON); gx_shut(1); gx_nrm(1, n_lean); gx_mode(M_LIT); light_rack(); for (i = 0; i < 7; i++) { Tex *t; if (place_[i].tile == 255 || place_[i].away) continue; mtx_slot(m, i);
      if (place_[i].up > 0 && place_[i].flags & 1) { u32 c = vid_rgba[DX_ACCENT]; gx_mtx(1, m); gx_shut(0); gx_mode(M_PLAIN); gx_konst(c >> 24, c >> 16, c >> 8, 255); gx_quad(-21, -21.5f, 42, 46, -1, 0, 0, 0, 0); gx_shut(1); gx_mode(M_LIT); gx_konst(110, 100, 78, 255); }
      t = face(place_[i].tile, place_[i].flags & 2 ? DX_LAST : DX_TILE, 1, signs_ ? SIGN_(i) : 0); t->linear = place_[i].up != 0 && place_[i].up != 1; gx_tex(0, t); gx_mtx(1, m); tone(place_[i].tile, AMB_R); gx_call(m_big.at, m_big.n); } }
  /* those in the air, nearer than all else; first their shadows, wider and weaker the higher they are */
  { u8 any = 0; for (i = 0; i < 14; i++) if (fl[i].on && (s32)(now_ms() - fl[i].t0) >= 0) { float n[9], s, z, q; V3 a; z = mtx_fly(&fl[i], m, n, &a, &s); gx_use(0); gx_z(Z_OFF); gx_shut(0); q = (fl[i].big ? 38 : 24) * s * (1 + z * .004f); cast(a.x - q * .5f + z * .34f + 3, a.y - q * .5f + z * .40f + 3, q, q, (u8)(170 / (1 + z * .016f))); any = 1; }
    if (any) { light_board(); for (i = 0; i < 14; i++) if (fl[i].on && (s32)(now_ms() - fl[i].t0) >= 0) { float n[9], s; V3 a; Tex *t; mtx_fly(&fl[i], m, n, &a, &s); gx_use(1); gx_mtx(1, m); gx_nrm(1, n); gx_mode(M_LIT); gx_z(Z_ON); gx_shut(1); gx_konst(110, 100, 78, 255); t = face(fl[i].tile, fl[i].kind, fl[i].big, 0); t->linear = 1; gx_tex(0, t); tone(fl[i].tile, AMB_B); if (fl[i].big) gx_call(m_big.at, m_big.n); else gx_call(m_tile.at, m_tile.n); } } } }
static void *xfb[3];          /* one is on the screen, one is next, one is drawn */ static u8 back; static u32 t_0;
/* the pieces that a small model needs so that all four are not drawn when there is only the flat picture: then one, dot for dot, is enough */
static void draw(void) { u8 k; t_0 = count_(); if (shadnew && !opt.flat) shadows();
  if (opt.flat) { gx_scissor(0, 0, 640, 480); gx_shut(0); gx_z(Z_OFF); gx_use(0); gx_ortho(0, 0, 640, 480); gx_tex(0, &t_pict); gx_mode(M_PIC); gx_quad(0, 0, 640, 480, 0, -20 / 600.f, -20 / 440.f, 620 / 600.f, 460 / 440.f); UNDER }
  else { for (k = 0; k < 4; k++) { float X = k & 1 ? 320 : 0, Y = k & 2 ? 240 : 0; gx_scissor(0, 0, 640, 480); scene(X, Y); gx_scissor(0, 0, 640, 480); gx_copytex((u8 *)t_big.at + (k & 1 ? 80 * 64 : 0) + (k & 2 ? 60 * 160 * 64 : 0), 0, 0, 640, 480, TF_RGBA8, 160 * 64, 1, 1); }
    gx_shut(0); gx_z(Z_OFF); gx_use(0); gx_ortho(0, 0, 640, 480); gx_tex(0, &t_big); gx_mode(M_PIC); gx_quad(0, 0, 640, 480, 0, 0, 0, 1, 1); }
  gx_copyxfb(xfb[back], opt.steady); gx_end(); t3_cpu = count_() - t_0; }
/* ---- once a picture ---- */
static u8 sent;
static void camera(u32 t) { float u, e; if (!cam_on) return; u = (s32)(t - cam_t) / 620.f; if (u < 0) u = 0; if (u >= 1 || opt.still) { cam_on = 0; camx = camy = 0; zoom = 1; want_ = 1; return; } e = sin_(u * 3.14159265f); e *= e; camx = cam_x * e; camy = cam_y * e; zoom = 1 + .022f * e; want_ = 1; }
static void look(s16 sq) { if (opt.still || cam_on || opt.flat) return; cam_on = 1; cam_t = now_ms() + 60; fx_ = EDGE + L->bx + (sq & 15) * 25 + 12; fy_ = EDGE + L->by + (sq >> 4) * 25 + 12; cam_x = (fx_ - 223.5f) * 1.1f; cam_y = (fy_ - 223.5f) * .9f; }
u8 t3_tick(void) { u8 i, any = cam_on; u32 t = now_ms(); if (sent == 1) { if (!gx_idle()) return 1; t3_all = count_() - t_0; if (t3_all > t3_worst) t3_worst = t3_all; t3_n++; vi_show(xfb[back]); { void *s = vi_shown; u8 k = back; for (i = 0; i < 3; i++) if (i != back && xfb[i] != s) k = i; back = k; } sent = 0; }
  if (!opt.flat) { for (i = 0; i < 14; i++) if (fl[i].on) { any = 1; want_ = 1; if ((s32)(t - fl[i].t0) >= fl[i].dur) land(&fl[i]); } for (i = 0; i < 7; i++) { float to = place_[i].flags & 1 && place_[i].tile != 255 ? 1 : 0, *u = &place_[i].up; if (*u != to) { if (!SLOWLY) *u = to; else if (*u < to) { *u += .17f; if (*u > to) *u = to; } else { *u -= .17f; if (*u < to) *u = to; } want_ = 1; any = 1; } } camera(t); }
  if (want_) { extern void vid_new(void); want_ = 0; vid_new(); draw(); sent = 1; any = 1; } return any; }
void t3_wanted(void) { want_ = 1; }
void t3_set(u8 i, u8 tile, u8 kind) { u8 k, was = cell[i].tile; if (was == tile && cell[i].kind == kind) return; if (was != tile) { cancel(i, 255); shadnew = 1; } want_ = 1; if (SLOWLY && was != tile) {
    if (!tile && cell[i].kind == DX_PLACED && ngone < 7) { gone[ngone].tile = was & 0x80 ? 0 : was; gone[ngone++].cell = i; }
    else if (!was && kind == DX_PLACED) { for (k = 0; k < np && psq[k] != i; k++) ; if (k < np) fly(tile, DX_TILE, i, 255, slot_at(pslot[k], held == pslot[k]), 1, 0, 190, 46, 1); }
    else if (!was && kind == DX_LAST) { V3 a = cell_at(i); u32 t = now_ms(); if (t - dropt > 60) { drops = 0; look(i); } dropt = t; a.z = 130; fly(tile, kind, i, 255, a, 1, drops++ * 60, 240, 0, 0); } }
  cell[i].tile = tile; cell[i].kind = kind; }
void t3_rack(const u16 *w, u8 held_, u8 marked, u8 chord_) { u8 i, j, was[7], from[7], n = 0; want_ = 1; for (i = 0; i < 7; i++) { was[i] = place_[i].tile; from[i] = 255; }
  for (i = 0; i < 7; i++) if ((u8)w[i] != was[i]) { cancel(255, i); n++; }
  if (SLOWLY && n) for (i = 0; i < 7; i++) { u8 t = (u8)w[i]; if (t == was[i] || t == 255) continue; for (j = 0; j < ngone && gone[j].tile != t; j++) ; if (j < ngone) { V3 a = cell_at(gone[j].cell); gone[j].tile = 254; place_[i].tile = t; fly(t, DX_TILE, 255, i, a, 24 / 38.f, 0, 190, 46, 1); continue; }
      for (j = 0; j < 7 && !(was[j] == t && (u8)w[j] != t); j++) ; if (j < 7) { was[j] = 253; fly(t, DX_TILE, 255, i, slot_at(j, 0), 1, 0, 220, i < j ? 30 : 14, 1); } else { V3 a = slot_at(i, 0); a.z = 110; a.y -= 1; fly(t, DX_TILE, 255, i, a, 1, i * 45, 240, 0, 1); } }
  ngone = 0; for (i = 0; i < 7; i++) { place_[i].tile = (u8)w[i]; place_[i].flags = (held_ == i) | (marked >> i & 1) << 1; } signs_ = chord_; if (side != P_TITLE) quiet = 0; (void)from; }
void t3_clear(void) { u8 i; for (i = 0; i < 14; i++) fl[i].on = 0; memset(cell, 0, sizeof cell); for (i = 0; i < 7; i++) { place_[i].tile = 255; place_[i].away = 0; place_[i].up = 0; } ngone = 0; quiet = 1; want_ = shadnew = 1; cam_on = 0; camx = camy = 0; zoom = 1; }
void t3_show_rack(u8 on) { if (on && !rackon) quiet = 0; if (on != rackon) want_ = 1; rackon = on; }
void t3_init(void) { u8 i; gx_init(); for (i = 0; i < 3; i++) { u32 k; xfb[i] = room(640 * 480 * 2); for (k = 0; k < 640 * 480 / 2; k++) ((u32 *)xfb[i])[k] = 0x10801080; cache_out(xfb[i], 640 * 480 * 2); } pict = t_pict.at = room(600 * 440 * 4); t_pict.w = 600; t_pict.h = 440; t_pict.fmt = TF_RGBA8; t_big.at = room(640 * 480 * 4); t_big.w = 640; t_big.h = 480; t_big.fmt = TF_RGBA8; t_s1.w = t_s2.w = 200; t_s1.h = t_s2.h = 204; t_s1.fmt = t_s2.fmt = TF_I8; t_s1.linear = t_s2.linear = 1; t_s1.at = room(200 * 204); t_s2.at = room(200 * 204); txmem = room(NTEX * FTEX); textures(); L = &layouts[0]; tile_make(&m_tile, 24, 24, TALL, 24, 24, 2.2f); tile_make(&m_big, 38, 39, RTALL, 40, 40, 3); rack_make(); vi_start(xfb[1], 480, 0); back = 0; gx_wait(); gx_end(); gx_wait(); }
