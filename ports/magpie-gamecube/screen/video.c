/* Finding the card, setting and leaving the modes, palettes */
#include "vid.h"
#include "ink.h"
#if defined(__DJGPP__)
#include <dpmi.h>
#include <string.h>
#include <sys/movedata.h>
u16 vsel; u32 vbase;
void bios10(BRegs *r) { __dpmi_regs d; memset(&d, 0, sizeof d); d.x.ax = r->ax; d.x.bx = r->bx; d.x.cx = r->cx; d.x.dx = r->dx; __dpmi_int(0x10, &d); r->ax = d.x.ax; r->bx = d.x.bx; r->cx = d.x.cx; r->dx = d.x.dx; }
#define BDA(o) _farpeekb(_dos_ds, 0x400 + (o))
#define BDASET(o, v) _farpokeb(_dos_ds, 0x400 + (o), (v))
#elif defined(VID16)
u16 vseg;
#ifdef GAME
void __cdecl __far bios86(u8 n, void *r); void bios10(BRegs *r) { bios86(0x10, r); }
#else
void bios10(BRegs *r) { union REGS a; a.x.ax = r->ax; a.x.bx = r->bx; a.x.cx = r->cx; a.x.dx = r->dx; int86(0x10, &a, &a); r->ax = a.x.ax; r->bx = a.x.bx; r->cx = a.x.cx; r->dx = a.x.dx; }
#endif
#define BDA(o) (*(u8 __far *)MK_FP(0x40, (o)))
#define BDASET(o, v) (*(volatile u8 __far *)MK_FP(0x40, (o)) = (u8)(v))
#else
void bios10(BRegs *r) { r->ax = 0; }
#define BDA(o) 0
#define BDASET(o, v)
#endif
Vid vid; u16 vid_epoch; u8 vid_banked; static u8 equip, eqsaved;
u8 vfmt; u16 vpitch, vovf, vback; u8 ipat[NINK][4], iidx[32]; u16 selx, sely, selr, selb;

static u16 b10(u16 ax, u16 bx, u16 cx, u16 dx) { BRegs r; r.ax = ax; r.bx = bx; r.cx = cx; r.dx = dx; bios10(&r); return r.ax; }
static void where(u16 seg) {
#ifdef VID16
  vseg = seg;
#elif defined(__DJGPP__)
  vsel = _dos_ds; vbase = (u32)seg << 4;
#endif
  (void)seg; }
#ifndef VSIM
/* is there a 6845 at this port: does its cursor register remember? */
static u8 crtc_at(u16 p) { u8 old, a, b; volatile u8 w; OUTB(p, 15); old = INB(p + 1); OUTB(p + 1, 0x5A); for (w = 0; w < 50; w++) ; a = INB(p + 1); OUTB(p + 1, 0x25); for (w = 0; w < 50; w++) ; b = INB(p + 1); OUTB(p + 1, old); return a == 0x5A && b == 0x25; }
/* on a Hercules bit 7 of the status port follows the vertical sync; on IBM's card it never changes. A picture takes 20 ms, a read 1 us or more */
static u8 herc_at(void) { u16 i; u8 a = INB(0x3BA) & 0x80; for (i = 0; i < 60000U; i++) if ((INB(0x3BA) & 0x80) != a) return 1;
  /* or it did not move because an emulator (DOSBox-X) keeps it still: then by the memory. IBM's card has 4 KB, seen again every 4 KB */
  { u8 o, q, r; volatile u8 w; OUTB(0x3BF, 1); where(0xB000); VBEGIN(); o = VR(VAT(0)); q = VR(VAT(0x7000)); VW(VAT(0), 0x5A); VW(VAT(0x7000), 0x25); for (w = 0; w < 50; w++) ; r = VR(VAT(0)) == 0x5A && VR(VAT(0x7000)) == 0x25; VW(VAT(0x7000), q); VW(VAT(0), o); if (!r) OUTB(0x3BF, 0); return r; } }
#endif
#ifdef BACKBUF
#include <stdlib.h>
#include <string.h>
u8 *vid_ram; static u32 marks[96];      /* a bit for each 32 x 8 pixels */
u8 vid_hush; u8 vid_dirty(void) { u8 i; for (i = 0; i < 96; i++) if (marks[i]) return 1; return 0; }
void g_mark(s16 x, s16 y, s16 w, s16 h) { s16 x1 = x + w, y1 = y + h; u32 m; if (vid_hush) return; if (x < 0) x = 0; if (y < 0) y = 0; if (x1 > (s16)vid.l->w) x1 = vid.l->w; if (y1 > (s16)vid.l->h) y1 = vid.l->h; if (x >= x1 || y >= y1) return; x >>= 5; x1 = (x1 - 1) >> 5; m = (x1 == 31 ? 0xFFFFFFFFUL : (1UL << (x1 + 1)) - 1) & ~((1UL << x) - 1); for (y >>= 3, y1 = (y1 - 1) >> 3; y <= y1; y++) marks[y] |= m; }
#endif
#if defined BIGMODES && defined VSIM
static u8 vesa_set(u8 k) { static const u16 w[3] = {640, 800, 1024}; vpitch = w[k]; return 1; }
static void lfb_free(void) { }
u32 vseek(u32 o, u32 *fit) { *fit = 0x7FFFFFFFUL; return o; }
u16 vid_linear(void) { return 0; }
u8 sim_card[1024UL * 768];             /* the pretend card gets only what is marked, as a real one does */
void vid_flush(void) { u16 b, i, y; for (b = 0; b < 96; b++) { for (i = 0; i < 32; i++) if (marks[b] >> i & 1) for (y = b * 8; y < b * 8 + 8 && y < vid.l->h; y++) if (i * 32 < vid.l->w) memcpy(sim_card + (u32)y * vid.l->w + i * 32, vid_ram + (u32)y * vid.l->w + i * 32, vid.l->w - i * 32 < 32 ? vid.l->w - i * 32 : 32); marks[b] = 0; } }
#elif defined BIGMODES
static struct { u16 num, gran; u32 pitch, phys; u8 win; } ves[3]; static u16 vesver; static u32 bankat; static u16 gran, winrd; static int lfbsel = -1; static __dpmi_meminfo lfbmap;
static const u16 vesw[3] = {640, 800, 1024}, vesh[3] = {480, 600, 768};
static u16 vesa_find(void) { __dpmi_regs r; u8 b[512]; u16 list[256], n = 0, i, k, got = 0; u32 p; memset(ves, 0, sizeof ves);
  memset(b, 0, 512); memcpy(b, "VBE2", 4); dosmemput(b, 512, __tb); memset(&r, 0, sizeof r); r.x.ax = 0x4F00; r.x.es = __tb >> 4; r.x.di = __tb & 15; __dpmi_int(0x10, &r); if (r.x.ax != 0x4F) return 0;
  dosmemget(__tb, 512, b); if (memcmp(b, "VESA", 4)) return 0; vesver = b[4] | b[5] << 8; p = (u32)(b[16] | b[17] << 8) * 16 + (b[14] | b[15] << 8);
  for (; n < 255; n++) { list[n] = _farpeekw(_dos_ds, p + 2 * n); if (list[n] == 0xFFFF) break; }
  for (i = 0; i < n; i++) { memset(b, 0, 256); dosmemput(b, 256, __tb); memset(&r, 0, sizeof r); r.x.ax = 0x4F01; r.x.cx = list[i]; r.x.es = __tb >> 4; r.x.di = __tb & 15; __dpmi_int(0x10, &r); if (r.x.ax != 0x4F) continue; dosmemget(__tb, 256, b);
#define W16(o) (b[o] | b[(o) + 1] << 8)
    if ((b[0] & 0x19) != 0x19 || b[25] != 8 || b[24] != 1 || b[27] != 4) continue;      /* there, in color, graphics; 8 bits, one plane, packed */
    for (k = 0; k < 3; k++) if (W16(18) == vesw[k] && W16(20) == vesh[k] && !ves[k].num) { ves[k].num = list[i]; ves[k].gran = W16(4) ? W16(4) : 64; ves[k].pitch = W16(16); ves[k].win = (b[2] & 2 ? 0 : 1) | (b[0] & 0x40 ? 2 : 0); if (vesver >= 0x200 && (b[0] & 0x80)) ves[k].phys = W16(40) | (u32)W16(42) << 16; got |= 1 << k; } }
  return got; }
static void setbank(u16 b) { __dpmi_regs r; memset(&r, 0, sizeof r); r.x.ax = 0x4F05; r.x.dx = b; __dpmi_int(0x10, &r); if (winrd) { memset(&r, 0, sizeof r); r.x.ax = 0x4F05; r.x.bx = 1; r.x.dx = b; __dpmi_int(0x10, &r); } }
/* the address of byte o of the picture, and how many bytes follow it in the window */
u32 vseek(u32 o, u32 *fit) { u16 b; if (lfbsel >= 0) { *fit = 0x7FFFFFFFUL; return o; } if (o < bankat || o >= bankat + 65536UL) { b = o / ((u32)gran << 10); bankat = b * ((u32)gran << 10); setbank(b); } *fit = bankat + 65536UL - o; return 0xA0000UL + o - bankat; }
static void lfb_free(void) { if (lfbsel < 0) return; __dpmi_free_ldt_descriptor(lfbsel); __dpmi_free_physical_address_mapping(&lfbmap); lfbsel = -1; }
static u8 lfb_get(u32 phys, u32 size) { size = (size + 0xFFFF) & ~0xFFFFUL; lfbmap.address = phys; lfbmap.size = size; if (__dpmi_physical_address_mapping(&lfbmap)) return 0; lfbsel = __dpmi_allocate_ldt_descriptors(1); if (lfbsel < 0) return 0; __dpmi_set_segment_base_address(lfbsel, lfbmap.address); __dpmi_set_segment_limit(lfbsel, size - 1); return 1; }
#ifdef BACKBUF
void vid_flush(void) { u16 band, i, j, y; u32 fit, p, o, n, k; const u8 *s; if (vfmt != FM_8) return; for (band = 0; band < 96; band++) { u32 m = marks[band]; if (!m) continue; marks[band] = 0;
    for (y = band * 8; y < band * 8 + 8 && y < vid.l->h; y++) for (i = 0; i < 32; i = j) { if (!(m >> i & 1)) { j = i + 1; continue; } for (j = i; j < 32 && (m >> j & 1); j++) ; n = (j - i) * 32; if (i * 32 + n > vid.l->w) n = vid.l->w - i * 32;
      s = vid_ram + (u32)y * vid.l->w + i * 32; o = (u32)y * vpitch + i * 32; while (n) { p = vseek(o, &fit); k = n > fit ? fit : n; movedata(_my_ds(), (unsigned)s, vsel, p, k); s += k; o += k; n -= k; } } } }
#endif
u16 vid_linear(void) { return lfbsel >= 0; }
static u8 vesa_set(u8 k) { __dpmi_regs r; u8 lin = !vid_banked && ves[k].phys && lfb_get(ves[k].phys, ves[k].pitch * vesh[k]);
  if (!lin && (ves[k].win & 2)) return 0;       /* has no window */
  memset(&r, 0, sizeof r); r.x.ax = 0x4F02; r.x.bx = ves[k].num | (lin ? 0x4000 : 0); __dpmi_int(0x10, &r); if (r.x.ax != 0x4F) { lfb_free(); return 0; }
  vpitch = ves[k].pitch; gran = ves[k].gran; winrd = ves[k].win & 1; vsel = lin ? lfbsel : _dos_ds; vbase = 0; bankat = 0; if (!lin) setbank(0); return 1; }
#else
u16 vid_linear(void) { return 0; }
#endif

u16 vid_detect(void) { u16 m = 0; vid.card = CARD_NONE; vid.hasvga = 0;
#ifndef VSIM
  { BRegs r; u8 mono; equip = BDA(0x10); eqsaved = 1; r.ax = 0x1A00; r.bx = r.cx = r.dx = 0; bios10(&r);
  if ((r.ax & 255) == 0x1A && ((r.bx & 255) == 7 || (r.bx & 255) == 8)) {        /* 0Ah to 0Ch are the MCGA of the smallest PS/2s, which has no planes: it is taken for a CGA */
     vid.card = CARD_VGA; vid.hasvga = 1; m = 1 << M_CGA4 | 1 << M_CGA2 | 1 << M_EGA | 1 << M_VGA; if (crtc_at(0x3B4) && herc_at()) m |= 1 << M_HERC; }
  else { r.ax = 0x1200; r.bx = 0x10; r.cx = r.dx = 0; bios10(&r);
    if ((r.bx & 255) != 0x10) { vid.card = CARD_EGA;            /* bh: 0 color; bl: 64 KB each, less one; cl: its switches, 3 and 9 an enhanced color monitor. 64 KB would give 4 colors only */
      if (!(r.bx >> 8)) { m = 1 << M_CGA4 | 1 << M_CGA2; r.cx &= 15; if ((r.bx & 255) && (r.cx == 3 || r.cx == 9)) m |= 1 << M_EGA; if (crtc_at(0x3B4) && herc_at()) m |= 1 << M_HERC; } }
    else { mono = (equip & 0x30) == 0x30; if (crtc_at(0x3D4)) { vid.card = CARD_CGA; m = 1 << M_CGA4 | 1 << M_CGA2; } if (crtc_at(0x3B4) && herc_at()) { if (mono || !m) vid.card = CARD_HERC; m |= 1 << M_HERC; } } } }
#ifdef BIGMODES
  if (vid.hasvga) m |= vesa_find() << M_S640;
#endif
#else
  m = 0xFF; vid.card = CARD_VGA;
#endif
  return vid.modes = m; }
u8 vid_best(void) { static const u8 o[] = {
#ifdef BIGMODES
  M_S800, M_S640,
#endif
  M_VGA, M_EGA, M_HERC, M_CGA2, M_CGA4}; u8 i; for (i = 0; i < sizeof o; i++) if (vid.modes >> o[i] & 1) return o[i]; return NMODES; }

/* ---- colors ---- */
/* 2 and 4 colors: each logical color is a pattern of 4 rows, 8 (4) pixels across, laid on the screen's own grid. S solid */
#define S(v) {v, v, v, v}
/* the board, the panel, and the panel's colors on a selected line */
static const u8 pat1[48][4] = {         /* dark; light is its negative */
 S(0), S(0), {0xCC, 0x66, 0x33, 0x99}, {0x88, 0x44, 0x22, 0x11}, {0xAA, 0x55, 0xAA, 0x55}, {0x22, 0, 0x88, 0}, S(255), S(255), S(255), S(255), S(255), S(0), S(255), S(0), S(255), S(255),
 S(0), S(0), {0xAA, 0x55, 0xAA, 0x55}, S(255), S(255), S(255), S(255), S(255), S(255), S(255), {0xAA, 0x55, 0xAA, 0x55}, S(255), S(255), S(255), S(0), S(0),
 S(255), S(255), S(0), S(0), S(0), S(0), S(255), S(0), S(0), S(0), S(0), S(0), S(0), S(0), S(0), S(0)};
static const u8 pat2[2][48][4] = {{     /* 0 black, 1 cyan, 2 red, 3 white */
 S(0), S(0), {0xAA, 0x88, 0xAA, 0x22}, {0x88, 0, 0x22, 0}, {0x55, 0x44, 0x55, 0x11}, {0x44, 0, 0x11, 0}, S(255), S(255), S(255), S(255), S(255), S(0), S(0x55), S(0xAA), S(0xAA), S(255),
 S(0), S(0), {0x44, 0x11, 0x44, 0x11}, S(255), S(0x55), S(0x55), S(255), S(0x55), S(0xAA), S(0x55), S(0xAA), S(255), S(0xAA), S(255), S(0), S(0),
 S(255), S(255), S(0), S(0), S(0), S(0xAA), S(255), S(0), S(0xAA), S(0), S(0), S(0), S(0), S(0), S(0), S(0)}, {
 S(255), S(255), {0xAA, 0xBB, 0xAA, 0xEE}, {0xBB, 0xFF, 0xEE, 0xFF}, {0x55, 0x77, 0x55, 0xDD}, {0x77, 0xFF, 0xDD, 0xFF}, S(0), S(0), S(0), S(0), S(0), S(255), S(0x55), S(0xAA), S(0xAA), S(0),
 S(255), S(255), {0x33, 0xCC, 0x33, 0xCC}, S(0), S(0), S(0xAA), S(0), S(0), S(0xAA), S(0x55), S(0xAA), S(0), S(0xAA), S(0), S(0), S(0),
 S(0), S(0), S(255), S(255), S(255), S(0xAA), S(0), S(0x55), S(0xAA), S(255), S(255), S(255), S(255), S(255), S(255), S(255)}};
/* 16 colors for board and panel together: which of them each logical color is, and what they are */
/*                                     BG EMP TW DW TL DL  .  .  .  .IVO INK AMB RED BLU GRY   BG PAN LIN TXT MUT BLU SEL GOO BAD P1 P2 AMB ORA BUS */
static const u8 map16[2][32] = {{      0, 1, 2, 3, 4, 5, 11,11,11,11, 6, 0, 7, 8, 9,10,        0, 1,10,11,12, 9,13,14,15, 9,14, 7, 7, 0, 0, 0},
                                {      0, 1, 2, 3, 4, 5, 11,11,11,11, 6,11, 7, 8, 9,10,        0, 0, 1,11,10, 9,13,14, 8, 9,14,12,15, 0, 0, 0}};
static const u8 egamap[32] = {         0, 1, 2, 3, 4, 5, 11,11,11,11, 6, 0, 7, 8, 9,10,        0, 0, 1,11,12, 9,13,14,15, 9,14, 7, 7, 0, 0, 0};      /* dark, on an EGA: the panel black, for want of a dark enough gray */
static const u8 vga16[2][48] = {
 {0x14,0x16,0x1b, 0x26,0x2a,0x34, 0x8e,0x2a,0x36, 0x66,0x33,0x62, 0x27,0x4a,0x98, 0x1f,0x62,0x70, 0xef,0xe3,0xc8, 0xf5,0xc9,0x6a, 0xb4,0x1a,0x1a, 0x4f,0x8f,0xea, 0x6c,0x6f,0x7c, 0xe6,0xe8,0xee, 0xa3,0xa9,0xb7, 0x2a,0x3a,0x58, 0x5f,0xc2,0x7a, 0xf0,0x71,0x78},
 {0xf4,0xf5,0xf7, 0xd0,0xd4,0xdc, 0xf4,0x98,0x98, 0xf4,0xc0,0xd8, 0x98,0xb8,0xf4, 0xac,0xe0,0xea, 0xec,0xd6,0xa0, 0xf5,0xb2,0x3c, 0xb3,0x1c,0x1a, 0x1f,0x5f,0xbf, 0x5b,0x62,0x70, 0x1b,0x1e,0x24, 0x9a,0x5c,0x00, 0xc8,0xdc,0xfa, 0x1f,0x7a,0x3a, 0xb8,0x50,0x00}};
/* EGA: bits 5 to 0 are r g b R G B, a third and two thirds of the light */
#define E(r, g, b) (((r) & 1) << 5 | ((g) & 1) << 4 | ((b) & 1) << 3 | ((r) & 2) << 1 | ((g) & 2) | ((b) & 2) >> 1)
static const u8 ega16[2][16] = {
 {E(0,0,0), E(0,0,0), E(1,0,0), E(1,0,1), E(0,0,2), E(0,1,1), E(3,3,2), E(3,2,1), E(2,0,0), E(1,2,3), E(1,1,1), E(3,3,3), E(2,2,2), E(0,0,2), E(1,3,1), E(3,1,1)},
 {E(3,3,3), E(3,3,3), E(3,2,2), E(3,2,3), E(2,2,3), E(2,3,3), E(3,3,2), E(3,2,1), E(2,0,0), E(0,1,3), E(1,1,1), E(0,0,0), E(2,1,0), E(2,3,3), E(0,1,0), E(2,1,0)}};
#ifdef BIGMODES
/* the consoles' own colors (common/big.c): board and panel, dark and light; the panel's last two are ours: T_BLANK, T_BLANKM */
static const u32 full[2][32] = {
 {0x14161b, 0x262a34, 0x7e2a34, 0x5c3358, 0x274a90, 0x1f5a68, 0xffb0b0, 0xf0b0d0, 0xa8c8ff, 0x9adcf0, 0xefe3c8, 0x14110c, 0xf5c96a, 0xb41a1a, 0x4f8fea, 0x6c6f7c,
  0x14161b, 0x1c1f26, 0x2e3340, 0xe6e8ee, 0xa3a9b7, 0x4f8fea, 0x2a3a58, 0x5fc27a, 0xf07178, 0x5b9bd5, 0x3fa96b, 0xf5c96a, 0xf0a050, 0x14161b, 0xff7070, 0xd06a6e},
 {0xf4f5f7, 0xd9dce4, 0xf4a4a4, 0xf4c4dc, 0xa4c0f4, 0xb4e4ec, 0x8f2424, 0x7a2e4c, 0x1f4a88, 0x1f5368, 0xecd6a0, 0x14110c, 0xf5b23c, 0xb41a1a, 0x1f5fbf, 0x6c6f7c,
  0xf4f5f7, 0xffffff, 0xc3c8d2, 0x1b1e24, 0x5b6270, 0x1f5fbf, 0xc8dcfa, 0x1f7a3a, 0xb3261e, 0x375d80, 0x266540, 0x9a5c00, 0xb85000, 0xf4f5f7, 0xcc1420, 0xc03038}};
#endif
#ifdef BACKBUF
void vid_dac(u8 first, u16 n, const u8 *p) { OUTB(0x3C8, first); for (n *= 3; n--; ) OUTB(0x3C9, *p++); }
#endif
static void dac(u8 i, u8 r, u8 g, u8 b) { OUTB(0x3C8, i); OUTB(0x3C9, r >> 2); OUTB(0x3C9, g >> 2); OUTB(0x3C9, b >> 2); }
void vid_theme(u8 light) { u8 i, k; light = light != 0; vid.light = light; vid_epoch++; selr = 0;
  if (vfmt == FM_1 || vfmt == FM_2) { for (i = 0; i < NINK; i++) for (k = 0; k < 4; k++) ipat[i][k] = vfmt == FM_2 ? pat2[light][i][k] : light ? (u8)~pat1[i][k] : pat1[i][k];
    if (vfmt == FM_2 && vid.card >= CARD_EGA) { b10(0x1000, 0x1301, 0, 0); b10(0x1000, 0x1402, 0, 0); b10(0x1000, 0x1703, 0, 0); }      /* these cards do not know the CGA's cyan, red and white */
    else if (vfmt == FM_2) { OUTB(0x3D9, 0x30); BDASET(0x66, 0x30); } return; }
  for (i = 0; i < 32; i++) iidx[i] = vfmt == FM_8 ? i : vid.mode == M_EGA && !light ? egamap[i] : map16[light][i];
#ifdef BIGMODES
  if (vfmt == FM_8) { for (i = 0; i < 32; i++) { u32 c = full[light][i]; dac(i, c >> 16, c >> 8, c); } return; }
#endif
  if (vid.mode == M_EGA) { for (i = 0; i < 16; i++) b10(0x1000, (u16)ega16[light][i] << 8 | i, 0, 0); }
  else for (i = 0; i < 16; i++) { b10(0x1000, (u16)i << 8 | i, 0, 0); dac(i, vga16[light][i * 3], vga16[light][i * 3 + 1], vga16[light][i * 3 + 2]); } }

void vid_rgb(u8 i, u8 *o) { o[0] = o[1] = o[2] = 0;
#ifdef BIGMODES
  if (vfmt == FM_8) { if (i < 32) { o[0] = full[vid.light][i] >> 16; o[1] = full[vid.light][i] >> 8; o[2] = full[vid.light][i]; } return; }
#endif
  if (vfmt != FM_4 || i > 15) return; if (vid.mode == M_EGA) { u8 e = ega16[vid.light][i]; o[0] = ((e >> 1 & 2) | (e >> 5 & 1)) * 85; o[1] = ((e & 2) | (e >> 4 & 1)) * 85; o[2] = ((e << 1 & 2) | (e >> 3 & 1)) * 85; }
  else { o[0] = vga16[vid.light][i * 3]; o[1] = vga16[vid.light][i * 3 + 1]; o[2] = vga16[vid.light][i * 3 + 2]; } }

/* ---- modes ---- */
static const u8 hgr[12] = {0x35, 0x2D, 0x2E, 0x07, 0x5B, 0x02, 0x57, 0x57, 0x02, 0x03, 0, 0}, htx[12] = {0x61, 0x50, 0x52, 0x0F, 0x19, 0x06, 0x19, 0x19, 0x02, 0x0D, 0x0B, 0x0C};
static void herc6845(const u8 *t) { u8 i; for (i = 0; i < 12; i++) { OUTB(0x3B4, i); OUTB(0x3B5, t[i]); } }
static void packed_(u8 f, u16 pitch, u16 over) { vfmt = f; vpitch = pitch; vovf = over; vback = over - pitch; }
static void herc_text(void) { u16 i; OUTB(0x3B8, 0); herc6845(htx); where(0xB000); VBEGIN(); for (i = 0; i < 4000; i += 2) { VW(VAT(i), ' '); VW(VAT(i + 1), 7); } OUTB(0x3BF, 0); OUTB(0x3B8, 0x28); }
static void card_equip(u8 mono) { if (vid.card == CARD_CGA || vid.card == CARD_HERC) BDASET(0x10, (BDA(0x10) & 0xCF) | (mono ? 0x30 : 0x20)); (void)mono; }
u8 vid_set(u8 mode) { if (mode >= NMODES || !(vid.modes >> mode & 1)) return 0; if (vid.l) vid_leave(); vid.mode = mode; vid.l = &layouts[mode]; vid.bpp = 1;
#ifdef VSIM
  sim_mode(mode);
#endif
  if (mode == M_CGA4 || mode == M_CGA2) { card_equip(0); b10(mode == M_CGA4 ? 5 : 6, 0, 0, 0); where(0xB800); packed_(mode == M_CGA4 ? FM_2 : FM_1, 80, 0x4000); if (mode == M_CGA4) vid.bpp = 2; }
  else if (mode == M_HERC) { OUTB(0x3BF, 1); OUTB(0x3B8, 0); herc6845(hgr); where(0xB000); packed_(FM_1, 90, 0x8000U); VBEGIN(); VSET(VAT(0), 0, 0x8000U); OUTB(0x3B8, 0x0A); }
  else if (mode == M_EGA || mode == M_VGA) { b10(mode == M_EGA ? 0x10 : 0x12, 0, 0, 0); where(0xA000); vfmt = FM_4; vpitch = 80; vid.bpp = 4; OUTW(0x3CE, 0x0F01); OUTW(0x3CE, 0x0003); OUTW(0x3CE, 0x0005); OUTW(0x3C4, 0x0F02); }
#ifdef BIGMODES
  else { if (!vesa_set(mode - M_S640)) { vid.l = 0; return 0; } vfmt = FM_8; vid.bpp = 8;
#ifdef BACKBUF
    if (!vid_ram) vid_ram = (u8 *)malloc(1024UL * 768); memset(vid_ram, 0, 1024UL * 768); memset(marks, 0, sizeof marks); g_mark(0, 0, vid.l->w, vid.l->h);
#endif
    }
#endif
  vid_theme(vid.light); if (vid.light) { g_fill(0, 0, vid.l->w, vid.l->h, 0); } return 1; }
void vid_leave(void) { if (!vid.l) return;
#ifdef BIGMODES
  lfb_free();
#endif
  if (vid.mode == M_HERC && vid.card != CARD_HERC) herc_text(); else if (vid.card == CARD_HERC) { if (vid.mode == M_HERC) { OUTB(0x3BF, 0); } card_equip(1); b10(7, 0, 0, 0); } else { if (vfmt == FM_4) { OUTW(0x3CE, 0x0001); OUTW(0x3CE, 0xFF08); } b10(3, 0, 0, 0); }
#ifndef VSIM
  if (eqsaved && (vid.card == CARD_CGA || vid.card == CARD_HERC)) BDASET(0x10, equip);
#endif
  vid.l = 0; }
