/* The drawing chip: its start, its state, copies out of its own memory. See gx.h. The order of the start and the values written follow libogc2's GX_Init (zlib licence), cut down to what is used here */
#include <string.h>
#include "gx.h"
#define CP(n) R16(0x0000 + (n) * 2)
#define PI(n) R32(0x3000 + (n) * 4)
#define PE(n) R16(0x1000 + (n) * 2)
#define FIFO 0x40000
static u32 genmode; static u8 mode_ = 255, zon = 255, cull = 255, busy;
static void hid2(u32 set) { u32 v; __asm__ volatile("mfspr %0,920" : "=r"(v)); v |= set; __asm__ volatile("mtspr 921,%0\n\tisync" : : "r"(0x0C008000)); __asm__ volatile("mtspr 920,%0\n\tisync" : : "r"(v)); }
static void w32(u8 r, u32 v) { CP(r) = (u16)v; CP(r + 1) = (u16)(v >> 16); }
void gx_init(void) { u8 i; u32 f = PHYS(room(FIFO)), e = f + FIFO - 4; CP(1) = 0; CP(2) = 3; w32(16, f); w32(18, e); w32(20, FIFO - 0x4000); w32(22, FIFO / 2); w32(24, 0); w32(26, f); w32(28, f); PI(3) = f; PI(4) = e; PI(5) = f; hid2(0x40000000); CP(1) = 0x11; PE(5) = 0x0F;       /* the processor's pipe goes to the chip through one ring in memory; "finished" may be asked for in the interrupt's cause register, but interrupts nobody */
  bp(0x69000000 | 0x0400 | (243000000 / 500 >> 11)); bp(0x46000000 | 0x0200 | (243000000 / 500 / 4224)); CP(3) = 0; cpw(0x20, 0); xf(0x1006, 0); bp(0x23000000); bp(0x24000000); bp(0x67000000); bp(0x0F0000FF); bp(0xFEFFFFFF);
  { static const u32 tm[16] = {0x8c0d8000, 0x900dc000, 0x8d0d8800, 0x910dc800, 0x8e0d9000, 0x920dd000, 0x8f0d9800, 0x930dd800, 0xac0da000, 0xb00dc400, 0xad0da800, 0xb10dcc00, 0xae0db000, 0xb20dd400, 0xaf0db800, 0xb30ddc00}; for (i = 0; i < 16; i++) bp(tm[i]); }
  bp(0x59000000 | (342 >> 1) << 10 | 342 >> 1); bp(0x22000606); xf(0x1005, 0); xf(0x103F, 1); xf(0x1012, 0); for (i = 0; i < 8; i++) { xf(0x1040 + i, 5 << 7); xf(0x1050 + i, 61); } xfn(0x0F0, 12); { static const float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}; for (i = 0; i < 12; i++) PIPEF = id[i]; }
  cpw(0x30, 60 << 6 | 60 << 12 | 60 << 18 | 60 << 24); cpw(0x40, 60 | 60 << 6 | 60 << 12 | 60 << 18); xf(0x1018, 60 << 6 | 60 << 12 | 60 << 18 | 60 << 24); xf(0x1019, 60 | 60 << 6 | 60 << 12 | 60 << 18);
  for (i = 0; i < 16; i++) bp((u32)(0x10 + i) << 24); for (i = 6; i < 15; i++) bp((u32)i << 24); bp(0x25000000); bp(0x26000000); bp(0x27000000); for (i = 0; i < 8; i++) bp((u32)(0xF6 + i) << 24 | (i == 0 ? 4 : i == 1 ? 14 : 0)); bp(0xF33F0000); bp(0xF4000000); bp(0xF5000000);
  bp(0xE8000000); bp(0xEE000000); bp(0xEF000000); bp(0xF0000000); bp(0xF1000000); bp(0xF2000000); bp(0x42000000); bp(0x43000040); bp(0x44000003); bp(0x68000000); bp(0x4E000100); bp(0x01666666); bp(0x02666666); bp(0x03666666); bp(0x04666666); bp(0x550003FF); bp(0x560003FF);
  bp(0x4F000000 | 0xFF00); bp(0x50000000); bp(0x51FFFFFF);      /* what a copy leaves behind: black, and as deep as can be */
  /* two kinds of corners: 0, a model's: place 3 x s16 with 6 bits behind the point, normal 3 x s8 with 6, texture 2 x s16 with 13. 1: floats, place and texture */
  cpw(0x70, 1 | 3 << 1 | 6 << 4 | 0 << 9 | 1 << 10 | 1 << 21 | 3 << 22 | 13 << 25 | 1 << 30); cpw(0x80, 0x80000000); cpw(0x90, 0); cpw(0x71, 1 | 4 << 1 | 1 << 21 | 4 << 22 | 1 << 30); cpw(0x81, 0x80000000); cpw(0x91, 0);
  xfn(0x101A, 6); PIPEF = 320; PIPEF = -240; PIPEF = 16777215; PIPEF = 320 + 342; PIPEF = 240 + 342; PIPEF = 16777215; gx_scissor(0, 0, 640, 480); { static const float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}; gx_mtx(0, id); } gx_use(0); gx_ortho(0, 0, 640, 480); gx_mode(M_PIC); gx_z(Z_OFF); gx_shut(0); gx_newtex(); busy = 0; }
void gx_scissor(int x, int y, int w, int h) { bp(0x20000000 | (x + 342) << 12 | (y + 342)); bp(0x21000000 | (x + 341 + w) << 12 | (y + 341 + h)); }
/* straight down, no vanishing point: what is higher comes nearer only by the models' own matrices (t3.c). Height -80 to 400 */
void gx_ortho(float x, float y, float w, float h) { xfn(0x1020, 7); PIPEF = 2 / w; PIPEF = -1 - 2 * x / w; PIPEF = -2 / h; PIPEF = 1 + 2 * y / h; PIPEF = -1 / 480.f; PIPEF = -80 / 480.f; PIPE32 = 1; }
void gx_vp(int w, int h) { xfn(0x101A, 6); PIPEF = w * .5f; PIPEF = h * -.5f; PIPEF = 16777215; PIPEF = w * .5f + 342; PIPEF = h * .5f + 342; PIPEF = 16777215; }
void gx_mtx(u8 s, const float m[12]) { u8 i; xfn(s * 12, 12); for (i = 0; i < 12; i++) PIPEF = m[i]; }
void gx_nrm(u8 s, const float m[9]) { u8 i; xfn(0x400 + s * 9, 9); for (i = 0; i < 9; i++) PIPEF = m[i]; }
void gx_use(u8 s) { u32 v = s * 3 | 60 << 6 | 60 << 12 | 60 << 18 | 60 << 24; cpw(0x30, v); xf(0x1018, v); }
void gx_newtex(void) { bp(0x66001000); bp(0x66001100); }
void gx_tex(u8 m, const Tex *t) { u8 f = t->linear ? 0x10 | 0x80 : 0; bp((u32)(0x80 + m) << 24 | t->wrap | t->wrap << 2 | f); bp((u32)(0x84 + m) << 24); bp((u32)(0x88 + m) << 24 | (u32)t->fmt << 20 | (t->h - 1) << 10 | (t->w - 1)); bp((u32)(0x94 + m) << 24 | PHYS(t->at) >> 5); if (!m) { bp(0x30000000 | (t->w - 1)); bp(0x31000000 | (t->h - 1)); } }
void gx_konst(u8 r, u8 g, u8 b, u8 a) { bp(0xE0800000 | (u32)a << 12 | r); bp(0xE1800000 | (u32)g << 12 | b); }
#define CE(a, b, c, d) ((a) << 12 | (b) << 8 | (c) << 4 | (d) | 1 << 19)
#define AE(a, b, c, d) ((a) << 13 | (b) << 10 | (c) << 7 | (d) << 4 | 1 << 19)
void gx_mode(u8 m) { u8 lit = m == M_LIT, tex = m != M_PLAIN, blend = m == M_DARK || m == M_PLAIN || m == M_PICA; if (m == mode_) return; mode_ = m;
  genmode = tex | (lit ? 2 : 0) << 4 | (lit ? 1 : 0) << 10 | (cull == 1 ? 1 : 0) << 14; bp(genmode); xf(0x103F, tex); xf(0x1009, lit ? 2 : 0); cpw(0x50, 1 << 9 | (lit ? 1 << 11 : 0)); cpw(0x60, tex); xf(0x1008, (lit ? 1 << 2 : 0) | tex << 4);
  bp(0x28000000 | (tex ? 1 << 6 : 0) | (lit ? 0 : 7) << 7 | (lit ? 1 << 19 : 7 << 19)); bp(0xF6000004 | 12 << 4 | 0x1C << 9 | 12 << 14 | 0x1C << 19); bp(0xF700000E | 12 << 4 | 0x1C << 9 | 12 << 14 | 0x1C << 19);
  if (m == M_PIC || m == M_PICA) { bp(0xC0000000 | CE(15, 15, 15, 8)); bp(0xC1000000 | AE(7, 7, 7, 4)); } else if (m == M_DARK) { bp(0xC0000000 | CE(15, 15, 15, 15)); bp(0xC1000000 | AE(7, 4, 6, 7)); } else if (m == M_ADD) { bp(0xC0000000 | CE(15, 8, 14, 15)); bp(0xC1000000 | AE(7, 7, 7, 4)); } else if (m == M_PLAIN) { bp(0xC0000000 | CE(15, 15, 15, 14)); bp(0xC1000000 | AE(7, 7, 7, 6)); }
  else { bp(0xC0000000 | CE(15, 8, 10, 15)); bp(0xC1000000 | AE(7, 7, 7, 4)); bp(0xC2000000 | CE(15, 10, 14, 0)); bp(0xC3000000 | AE(7, 7, 7, 0)); }
  /* light 0 falls on what faces it, as far as black; the second channel adds lights 1 (from the side: only what leans that way gets any) and 2 (what the surface mirrors) */
  xf(0x100E, lit ? 1 << 1 | 1 << 2 | 2 << 7 : 0); xf(0x100F, lit ? 1 << 1 | 3 << 3 | 1 << 9 : 0); xf(0x1010, 0); xf(0x1011, 0);
  bp(0x41000000 | (m == M_ADD ? 1 | 1 << 5 | 1 << 8 : blend ? 1 | 5 << 5 | 4 << 8 : 0) | 1 << 3 | 1 << 4); }
void gx_z(u8 on) { if (on == zon) return; zon = on; bp(0x40000000 | (on ? 1 | 3 << 1 | (on == Z_ON) << 4 : 0)); }
void gx_shut(u8 w) { if (w == cull) return; cull = w; bp(genmode = (genmode & ~(3u << 14)) | (w == 1 ? 1 : 0) << 14); }
void gx_quad(float x, float y, float w, float h, float z, float s0, float t0, float s1, float t1) { u8 i; PIPE8 = 0x81; PIPE16 = 4; for (i = 0; i < 4; i++) { u8 r = i == 1 || i == 2, d = i > 1; PIPEF = r ? x + w : x; PIPEF = d ? y + h : y; PIPEF = z; if (mode_ != M_PLAIN) { PIPEF = r ? s1 : s0; PIPEF = d ? t1 : t0; } } }
void gx_ambient(u32 a, u32 m) { xf(0x100A, a); xf(0x100B, 0xFF); xf(0x100C, m); xf(0x100D, 0xFFFFFFFF); }
void gx_light(u8 n, float x, float y, float z, float hx, float hy, float hz, u32 c, float a0, float a1, float a2, float k0, float k1, float k2) { xfn(0x603 + n * 16, 13); PIPE32 = c; PIPEF = a0; PIPEF = a1; PIPEF = a2; PIPEF = k0; PIPEF = k1; PIPEF = k2; PIPEF = x * 1048576; PIPEF = y * 1048576; PIPEF = z * 1048576; PIPEF = hx; PIPEF = hy; PIPEF = hz; }
void gx_call(const void *l, u32 n) { PIPE8 = 0x40; PIPE32 = PHYS(l); PIPE32 = n; }
static void filter(u8 soft) { if (soft) { bp(0x53000000 | 8 | 8 << 6 | 10 << 12 | 12 << 18); bp(0x54000000 | 10 | 8 << 6 | 8 << 12); } else { bp(0x53000000 | 21 << 12 | 22 << 18); bp(0x54000000 | 21); } }
static void before(u8 clear) { bp(0x40000000 | (clear ? 0x1F : 0)); bp(0x41000018); if (clear) bp(0x43000000); }
static void after(u8 clear) { u8 m = mode_, z = zon; if (clear) bp(0x43000040); mode_ = zon = 255; gx_mode(m); gx_z(z); }
void gx_copytex(void *to, int x, int y, int w, int h, u32 fmt, u16 stride, u8 half, u8 clear) { before(clear); filter(0); bp(0x49000000 | y << 10 | x); bp(0x4A000000 | (h - 1) << 10 | (w - 1)); bp(0x4D000000 | stride >> 5); bp(0x4B000000 | PHYS(to) >> 5); bp(0x52000000 | 3 | (fmt & 8) | (fmt & 7) << 4 | half << 9 | clear << 11 | 1 << 16); after(clear); bp(0x43000000 | (1 << 6)); bp(0x63000000); gx_newtex(); }
void gx_copyxfb(void *to, u8 soft, int w, u16 stride, u8 clear) { before(1); filter(soft); bp(0x49000000); bp(0x4A000000 | 479 << 10 | (w - 1)); bp(0x4D000000 | stride >> 5); bp(0x4E000100); bp(0x4B000000 | PHYS(to) >> 5); bp(0x52000000 | 3 | clear << 11 | 1 << 14 | 1 << 16); after(1); }
u8 gx_idle(void) { if (!busy) return 1; if (!(R32(0x3000) & 0x400)) return 0; PE(5) = 0x0F; busy = 0; return 1; }
void gx_wait(void) { u32 t = now_ms(); while (!gx_idle()) if (now_ms() - t > 500) { out("the drawing chip does not finish"); busy = 0; return; } }
void gx_end(void) { u8 i; u32 was = irq_off(); bp(0x45000002); for (i = 0; i < 8; i++) PIPE32 = 0; __asm__ volatile("sync"); busy = 1; irq_back(was); }
