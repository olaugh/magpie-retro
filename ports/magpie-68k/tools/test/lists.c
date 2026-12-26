/* On the host: the lists of plays of a real game (samplepos) on every screen, by g_play, with brackets and by weight, beside the board: OUT/NAME-page-light-styled.ppm. lists OUT [stress]: with stress, plays of 15 letters: cuts must stay 0 */
#define GY u16
#define GROWS const u8
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "draw.h"
#include "mach.h"
#include "big.h"
Surf scr; static u16 pal[16]; void m_palette(const u16 *r, u8 n) { memcpy(pal, r, 2 * n); }
void demo(void); extern u8 demo_scene;
static u8 mem[640 * 512 / 2 + 256] __attribute__((aligned(4))); static u16 y_;
static void surf(int w, int h, int pl, int inter) { int p; scr.w = w; scr.h = h; scr.planes = pl; scr.inter = inter; scr.step = inter ? 2 * pl : 2; scr.line = inter ? w / 8 * pl : w / 8; for (p = 0; p < 4; p++) scr.pl[p] = mem + 64 + (inter ? 2 * p : (u32)w / 8 * h * p); dst = &scr; }
static void save(const char *d, const char *n, int page, int li, int st) { char b[300]; FILE *f; int x, y; sprintf(b, "%s/%s-%d-%s-%s.ppm", d, n, page, li ? "light" : "dark", st ? "styled" : "brackets"); f = fopen(b, "wb"); fprintf(f, "P6 %d %d 255\n", scr.w, scr.h); for (y = 0; y < scr.h; y++) for (x = 0; x < scr.w; x++) { u16 c = pal[pix_get(x, y)]; int k; for (k = 8; k >= 0; k -= 4) fputc(*n == 'S' ? (c >> k & 15) / 2 * 255 / 7 : (c >> k & 15) * 17, f); } fclose(f); }
/* rows 10 to 15 as the ports write them */
static const char *pairs(const char *s, char *o) { char *b = o; int k = 1; for (; *s; s++) { if (*s == ' ') k = 0; if (k && *s == '1' && s[1] >= '0' && s[1] <= '5') { *b++ = '[' + s[1] - '0'; s++; } else *b++ = *s; } *b = 0; return o; }
static int sum; static void list_(const char *rk, u8 rw, const char *play, const char *fig, u8 c, u8 cf, u8 how, u8 bg, u8 strip) { char b[40]; u8 up = lay->fh == 8 || how & PL_SMALL ? 0 : 1, h = g_playh(how), n; if (lay->adv != 5) up = lay->fh != 8; pairs(play, b); n = g_play(0, rk, rw, b, fig, 0, 0, how, 0); if (y_ + n * h > lay->panh) return; g_fill(lay->panx, y_ - up, lay->panw, n * h, bg); if (strip) g_fill(lay->panx, y_ - up, lay->adv / 5 + 1, n * h, strip); g_play(y_ + (h == PLAYH), rk, rw, b, fig, c, cf, how, n); y_ += n * h; sum += n; }
static void head(void) { g_fill(lay->panx, 0, lay->panw, lay->panh, T_PANEL); y_ = 2 + (lay->fh == 8 ? 0 : 1); }
static void rule(void) { g_fill(lay->panx + 2, y_ + lay->rowh / 4 - 1, lay->panw - 4, 1, T_LINE); y_ += lay->rowh / 2; }
static const char *const hp[] = {"4C AX", "8A DIC(O)T", "B7 O(I)LSTONE", "A11 INION", "6K W(EL)K", "11F OESTrIN", "O3 ORDEAL", "B1 PYET", "5J BA(UR)", "3A D(E)G", "J11 (r)UDE", "O12 sIJO"}, *const hs[] = {"38", "24", "70", "27", "21", "81", "36", "28", "22", "18", "6", "37"};
static const char *const sp[] = {"6K W(EL)K", "6K W(EL)K", "B2 TWP", "12D (A)WK", "J11 (r)UDE", "O12 sIJO", "11F OESTrIN", "B2 DUP", "H2 TOWERIEr", "ex DDRU", "PASS"}, *const sf[] = {"4.9\t-153.9", "4.9\t-153.9", "4.0\t-161.3", "3.8\t-162.8", "3.5\t-163.9", "3.5\t-165.0", "3.3\t81.0", "3.1\t-167.5", "2.9\t-169.0", "100.0\t-170.1", "0.0\t-181.5"};
static const char *const lp[] = {"O15 OXYPHENBUTAZONE", "15A (O)X(YP)H(EN)B(U)T(AZON)E", "15H WmWMWMWMWMWMWMW", "11D QUIXOTRY", "11F o(E)S(T)R(I)N", "8A (WM)WM(WM)WM(WM)WMWMW"};
int main(int c, char **v) { static const struct { const char *n; int lay, pl, inter; } M[] = {{"ST-high", L_HIGH, 1, 1}, {"ST-med50", L_MED50, 2, 1}, {"ST-med60", L_MED60, 2, 1}, {"ST-low50", L_LOW50, 4, 1}, {"ST-low60", L_LOW60, 4, 1}, {"Amiga-PAL-4", L_PAL, 2, 0}, {"Amiga-PAL-16", L_PAL, 4, 0}, {"Amiga-NTSC-4", L_NTSC, 2, 0}, {"Amiga-NTSC-16", L_NTSC, 4, 0}, {"Amiga-PALlace-4", L_PALACE, 2, 0}, {"Amiga-NTlace-16", L_NTLACE, 4, 0}}; int m, li, st, i, stress = c > 2, bad = 0;
  for (m = 0; m < 11; m++) for (li = 0; li < 2; li++) for (st = 0; st < 2; st++) { memset(mem, 0xA5, sizeof mem); { const Layout *l = &layouts[M[m].lay]; surf(l->w, l->h, M[m].pl, M[m].inter); } d_begin(M[m].lay, li); if (st && !d_styles()) continue; d_styled = st; demo_scene = 1; demo(); cuts = 0; sum = 0;
      head(); if (!stress) { g_text(lay->panx + lay->pad, y_, "0 IN BAG", T_MUTED); y_ += lay->rowh; rule(); for (i = 0; i < 12; i++) list_("", 0, hp[i], hs[i], i & 1 ? T_MUTED : T_TEXT, i & 1 ? T_MUTED : T_TEXT, 0, i == 5 ? T_SEL : T_PANEL, i & 1 ? T_P2 : T_P1); } else for (i = 0; i < 6; i++) list_("", 0, lp[i], "1780", T_TEXT, T_TEXT, 0, i == 3 ? T_SEL : T_PANEL, T_P1); save(v[1], M[m].n, 1, li, st);
      head(); play_eqw = 6; g_text(lay->panx + lay->pad, y_, "TURN 10/14", T_AMBER); y_ += lay->rowh; rule(); list_("", 0, "PLAY", "WIN%\tEQ", T_MUTED, T_MUTED, PL_SMALL, T_PANEL, 0); if (!stress) for (i = 0; i < 11; i++) { list_("", 0, sp[i], sf[i], i == 1 ? T_GOOD : T_TEXT, i == 6 ? T_AMBER : T_MUTED, PL_SMALL, i == 4 ? T_SEL : T_PANEL, i == 4 ? T_BLUE : 0); if (!i) rule(); } else for (i = 0; i < 6; i++) list_("", 0, lp[i], "100.0\t-999.0", T_TEXT, T_MUTED, PL_SMALL, i == 3 ? T_SEL : T_PANEL, 0); save(v[1], M[m].n, 2, li, st);
      if (!stress) { head(); g_text(lay->panx + lay->pad, y_, "BIGGEST MISTAKES", T_MUTED); y_ += lay->rowh; for (i = 0; i < 6; i++) { char r[4]; sprintf(r, "%d", 3 * i + 1); list_(r, 2, hp[i + 2], i & 1 ? "-12.4%" : "-3.1%", i < 3 ? T_BAD : T_ORANGE, i < 3 ? T_BAD : T_ORANGE, 0, i == 1 ? T_SEL : T_PANEL, 0); } save(v[1], M[m].n, 3, li, st); }
      if (!li) printf("%s %s: %d lines, cuts %d %s\n", M[m].n, st ? "styled" : "brackets", sum, cuts, cuts ? cutword : ""); if (cuts) bad = 1; }
  return bad; }
