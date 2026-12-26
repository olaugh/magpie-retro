/* The heat map's squares, for dxtiles.c, which includes this. Colors: tools/mkheat.py. The shades at round corners and in labels are looked for in the palette as it is loaded, so dxdata.c can be made anew without this */
#include "dxheatdat.h"
#define HEATDARK (ramp_ == dx_ramp[0])
#ifdef PSX                      /* host/mkshades.c */
#include "../build/heatshades.h"
#define hcorner hcorners[!HEATDARK]
#define hlabel hlabels[!HEATDARK]
#else
static u8 hcorner[5][DX_HEATS][16], hlabel[5][DX_HEATS][16];
#endif
const u8 *dx_heat_colors(void) { return heatdac[!HEATDARK]; }
int dx_heat_ink(int n) { return DX_HEATFIRST + n - 1; }
#ifdef PSX
void dx_heat_ready(const u8 *dac) { (void)dac; }
#else
static u8 nearest(const u8 *dac, const int *q) {        /* q: 15 times 6 bits. As in dx_shades, a wrong tint is worse than a wrong depth */
  int j, best = 0x7FFFFFFF, d, i = 0; dac += 3 * DX_FIRST;
  for (j = DX_FIRST; j < DX_HEATFIRST + DX_HEATCOUNT; j++, dac += 3) { int u = 15 * dac[0] - q[0], v = 15 * dac[1] - q[1], w = 15 * dac[2] - q[2]; d = u * u + v * v + w * w + 2 * ((u - v) * (u - v) + (v - w) * (v - w)); if (d < best) { best = d; i = j; } }
  return (u8)i;
}
void dx_heat_ready(const u8 *dac) {
  int k, n, i, c, q[3]; const u8 *g = dac + 3 * DX_GROUND; static int done; if (done == 1 + HEATDARK) return; done = 1 + HEATDARK;     /* a theme's palette is always the same */
  for (k = 0; k < 5; k++) for (n = 0; n < DX_HEATS; n++) {
    int f = DX_HEATFIRST + k * DX_HEATS + n, ink = heatwhite[!HEATDARK][k] >> n & 1 ? 63 : 0; const u8 *p = dac + 3 * f;
    for (i = 0; i < 16; i++) { for (c = 0; c < 3; c++) q[c] = g[c] * (15 - i) + p[c] * i; hcorner[k][n][i] = i == 15 ? f : i ? nearest(dac, q) : DX_GROUND; for (c = 0; c < 3; c++) q[c] = p[c] * (15 - i) + ink * i; hlabel[k][n][i] = i ? nearest(dac, q) : f; }
  }
}
#endif
/* bonus as dx_square's */
static void heated(u8 *p, int pitch, const DxSize *z, int bonus, int n) {
  int star = bonus == DX_STAR, b = star ? 3 : bonus, c = dx_opt & DX_PLAIN ? 0 : b; Ramps l;
  if (n > DX_HEATS) n = DX_HEATS;
  l = (Ramps)&hlabel[c][n - 1]; box(p, pitch, z->sq, z->sq, z->csq, hcorner[c][n - 1], 0, 0);
  if (star) shape(p, pitch, z->star, l, flat); else if (b && !(dx_opt & DX_NOLABELS)) shape(p, pitch, z->lab + b - 1, l, flat);
}
