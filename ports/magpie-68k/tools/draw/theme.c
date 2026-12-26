/* Colors: the consoles' 32 (common/big.c) as patterns of 2 or 4 colors, or as 16. The tables are those of magpie-dos/screen/video.c (24 December 2026),
   but the four colors of an ST or an Amiga can be chosen, so they are near-black, blue, red and ivory instead of the CGA's. */
#include "draw.h"
#include "mach.h"
#include "ptr.h"
const Layout *lay; Vid vid; Ink inks[NINK]; u16 selx, sely, selr, selb;
#define S(v) {v, v, v, v}
static const u8 pat1[48][4] = {         /* light: the monitor turns them round */
 S(0), S(0), {0xCC, 0x66, 0x33, 0x99}, {0x88, 0x44, 0x22, 0x11}, {0xAA, 0x55, 0xAA, 0x55}, {0x22, 0, 0x88, 0}, S(255), S(255), S(255), S(255), S(255), S(0), S(255), S(0), S(255), S(255),
 S(0), S(0), {0xAA, 0x55, 0xAA, 0x55}, S(255), S(255), S(255), S(255), S(255), S(255), S(255), {0xAA, 0x55, 0xAA, 0x55}, S(255), S(255), S(255), S(255), S(255),
 S(255), S(255), S(0), S(0), S(0), S(0), S(255), S(0), S(0), S(0), S(0), S(0), S(0), S(0), S(0), S(0)};
static const u8 pat2[2][48][4] = {{     /* 0 black, 1 blue, 2 red, 3 ivory */
 S(0), S(0), {0xAA, 0x88, 0xAA, 0x22}, {0x88, 0, 0x22, 0}, {0x55, 0x44, 0x55, 0x11}, {0x44, 0, 0x11, 0}, S(255), S(255), S(255), S(255), S(255), S(0), S(0x55), S(0xAA), S(0xAA), S(255),
 S(0), S(0), {0x44, 0x11, 0x44, 0x11}, S(255), S(0x55), S(0x55), S(255), S(0x55), S(0xAA), S(0x55), S(0xAA), S(255), S(0xAA), S(255), S(0xAA), S(0xAA),
 S(255), S(255), S(0), S(0), S(0), S(0xAA), S(255), S(0), S(0xAA), S(0), S(0), S(0), S(0), S(0), S(0xAA), S(0xAA)}, {
 S(255), S(255), {0xAA, 0xBB, 0xAA, 0xEE}, {0xBB, 0xFF, 0xEE, 0xFF}, {0x55, 0x77, 0x55, 0xDD}, {0x77, 0xFF, 0xDD, 0xFF}, S(0), S(0), S(0), S(0), S(0), S(255), S(0x55), S(0xAA), S(0xAA), S(0),
 S(255), S(255), {0x33, 0xCC, 0x33, 0xCC}, S(0), S(0), S(0xAA), S(0), S(0), S(0xAA), S(0x55), S(0xAA), S(0), S(0xAA), S(0), S(0xAA), S(0xAA),
 S(0), S(0), S(255), S(255), S(255), S(0xAA), S(0), S(0x55), S(0xAA), S(255), S(255), S(255), S(255), S(255), S(0xAA), S(0xAA)}};
static const u8 map16[2][32] = {{      0, 1, 2, 3, 4, 5, 11,11,11,11, 6, 0, 7, 8, 9,10,        0, 1,10,11,12, 9,13,14,15, 9,14, 7, 7, 0,15,15},
                                {      0, 1, 2, 3, 4, 5, 11,11,11,11, 6,11, 7, 8, 9,10,        0, 0, 1,11,10, 9,13,14, 8, 9,14,12,15, 0, 8, 8}};
static const u16 pal4[2][4] = {{0x222, 0x6AE, 0xE44, 0xFED}, {0x112, 0x5AF, 0xD11, 0xFFF}};
static const u16 pal16[2][16] = {
 {0x112, 0x223, 0x923, 0x636, 0x259, 0x267, 0xFEC, 0xFC6, 0xB11, 0x59E, 0x778, 0xEEF, 0xAAB, 0x235, 0x6C7, 0xF77},
 {0xFFF, 0xDDE, 0xF99, 0xFCD, 0xABF, 0xADE, 0xEDA, 0xFB3, 0xB11, 0x15B, 0x567, 0x112, 0x950, 0xCDF, 0x173, 0xB50}};
static const u16 mono[2][2] = {{0x000, 0xFFF}, {0xFFF, 0x000}};
void d_theme(u8 light) { u8 i, k, p, n = vid.bpp; light = light != 0; vid.light = light; selr = 0;
  for (i = 0; i < NINK; i++) { Ink *q = &inks[i]; q->solid = 1; for (k = 0; k < 4; k++) { u16 v[4] = {0, 0, 0, 0}; u8 x;
      if (n == 1) v[0] = pat1[i][k] * 0x101; else if (n == 2) { u8 b = pat2[light][i][k]; for (x = 0; x < 16; x++) { u8 c = b >> (6 - 2 * (x & 3)) & 3; v[0] = v[0] << 1 | (c & 1); v[1] = v[1] << 1 | c >> 1; } }
      else { u8 c = map16[light][i & 31]; for (p = 0; p < 4; p++) v[p] = c >> p & 1 ? 0xFFFF : 0; }
      if (n == 2) { v[2] = v[0]; v[3] = v[1]; }      /* k_run2 wants a row's two longs the same */
      for (p = 0; p < 4; p++) { q->p[k][p] = v[p]; if (v[p] != 0 && v[p] != 0xFFFF) q->solid = 0; } }
    for (k = 1; k < 4; k++) for (p = 0; p < 4; p++) if (q->p[k][p] != q->p[0][p]) q->solid = 0; }
#ifdef POINTER
  ptr_in = n == 1 ? !light : n == 2 ? 3 : light ? 0 : 11; ptr_edge = n == 1 ? light : n == 2 ? 0 : light ? 11 : 0;
#endif
  m_palette(n == 1 ? mono[light] : n == 2 ? pal4[light] : pal16[light], 1 << n); }
void d_begin(u8 layout, u8 light) { lay = &layouts[layout]; vid.l = lay; vid.bpp = scr.planes; d_theme(light); }
