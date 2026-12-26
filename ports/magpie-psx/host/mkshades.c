/* build/heatshades.h: what dx_heat_ready() finds in the palette of each theme. The PlayStation needs a second for it, at the start and at every change of colors; a theme's palette is always the same, so it is found here */
#include <stdio.h>
#include <string.h>
#include "../dxtiles/dxtiles.c"
int main(void) { int t, k, n, i; printf("static const u8 hcorners[2][5][DX_HEATS][16] = {"); 
  for (int w = 0; w < 2; w++) { for (t = 0; t < 2; t++) { static u8 dac[768]; memcpy(dac + DX_FIRST * 3, dx_colors(t), DX_COUNT * 3); memcpy(dac + DX_HEATFIRST * 3, dx_heat_colors(), DX_HEATCOUNT * 3); dx_heat_ready(dac); printf("%s{", t ? "," : ""); for (k = 0; k < 5; k++) { printf("%s{", k ? "," : ""); for (n = 0; n < DX_HEATS; n++) { printf("%s{", n ? "," : ""); for (i = 0; i < 16; i++) printf("%d,", (w ? hlabel : hcorner)[k][n][i]); printf("}"); } printf("}\n"); } printf("}"); } printf("};\n%s", w ? "" : "static const u8 hlabels[2][5][DX_HEATS][16] = {"); }
  return 0; }
