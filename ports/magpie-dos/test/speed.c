/* How long drawing takes, by the BIOS's clock: speed [modes]. Writes OUT.TXT, last line END (tools/run5150.sh waits for it) */
#include <stdio.h>
#include "vid.h"
#include "app.h"
#include "big.h"
void demo(void);
#ifdef VID16
static u32 now(void) { u32 t; _disable(); t = *(volatile u32 __far *)MK_FP(0x40, 0x6C); _enable(); return t; }
#else
static u32 now(void) { return _farpeekl(_dos_ds, 0x46C); }
#endif
static void t_tile(u16 i) { d_square(i % 15, i / 15 % 15, 1 + i % 26, Q_TILE, 0, 0); }
static void t_empty(u16 i) { d_square(i % 15, i / 15 % 15, 0, 0, 0, 0); }
static void t_prem(u16 i) { d_square(i % 15, i / 15 % 15, 0, 0, 1 + i % 4, 0); }
static void t_cur(u16 i) { d_square(i % 15, i / 15 % 15, 0, 0, 0, D_CUR); }
static void t_rack(u16 i) { d_rack(i % 7, 1 + i % 26, 0); }
static void t_line(u16 i) { u16 y = 40 + i % 5 * vid.l->rowh; g_fill(vid.l->panx, y, vid.l->panw, vid.l->rowh, T_PANEL); g_text(vid.l->panx + vid.l->pad, y, "11D PLANETS 71 +4", T_TEXT); }
static void t_panel(u16 i) { (void)i; g_fill(vid.l->panx, 0, vid.l->panw, vid.l->h, T_PANEL); }
static void t_all(u16 i) { (void)i; demo(); }
static const struct { const char *n; void (*f)(u16); } T[8] = {{"tile on the board", t_tile}, {"empty square", t_empty}, {"premium square", t_prem}, {"cursor", t_cur}, {"rack tile", t_rack}, {"panel line, 15 letters", t_line}, {"panel cleared", t_panel}, {"whole screen", t_all}};
static char res[4000];
int main(int c, char **v) { const char *w = c > 1 ? v[1] : "01234567"; u16 rn = 0, n; u8 k; FILE *f; u32 t, e; vid_detect(); for (; *w; w++) if (vid_set(*w - '0')) { rn += sprintf(res + rn, "%s%s\n", vid.l->name, *w > '4' ? vid_linear() ? " linear" : " banked" : ""); for (k = 0; k < 8; k++) { t = now(); while (now() == t) ; t = now(); n = 0; do { T[k].f(n++); e = now() - t; } while (e < 36 && n < 65000U); { u32 us = e * 54925UL / n; rn += sprintf(res + rn, "  %-24s %7lu.%02lu ms\n", T[k].n, us / 1000, us % 1000 / 10); } } }
  vid_leave(); f = fopen("OUT.TXT", "w"); fprintf(f, "card %d, modes %02X\n%sEND\n", vid.card, vid.modes, res); fclose(f); printf("%s", res); return 0; }
