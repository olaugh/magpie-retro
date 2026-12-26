/* view.c on the Mac: into an array instead of the video RAM, game/test/robot.c */
extern u8 frameb[224][320]; void vdc_reg(u8 r, u16 v), vce_set(u8 v), vce_col(u16 n, u16 grb);
static void g_fill(u16 x, u8 y, u16 w, u8 h, u8 c) { int i, j; for (j = y; j < y + h && j < 224; j++) for (i = x; i < x + w && i < 320; i++) frameb[j][i] = c; }
static void g_bits(u16 x, u8 y, const u8 *p, u8 h, u8 c) { int i, j; for (j = 0; j < h && y + j < 224; j++) for (i = 0; i < 8; i++) if (p[j] >> (7 - i) & 1 && x + i < 320) frameb[y + j][x + i] = c; }
u8 rowlo[28], rowhi[28];
