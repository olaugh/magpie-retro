/* The three positions of samplepos/, drawn with src/neo.c. poke demo_scene and demo_light, then demo_go */
#include "app.h"
#include "big.h"
#include "screen.h"
#include "neo.h"
#include "../snap/samplepos/samplepos.h"
volatile u8 demo_scene, demo_light, demo_go; u8 let[2][256], bon[256]; static u8 kinds[256];
u8 nolabels, light, nopoints, kind, cur = 255, down, focus, slot[7], slotused[7], sel, side, phase, hintstale, msgend, hz; char line[32]; u8 ln; Game G; u8 you, clk;
u8 look(u8 i) { kind = kinds[i]; return let[0][i]; } void s_start(void) { ln = 0; line[0] = 0; } void s_ch(char c) { if (ln < 31) line[ln++] = c; line[ln] = 0; } void keep_clock(void) {} void screen_start(void); u16 packed(u16 x, u8 y, const char *t, u16 room, u8 c, u8 right) { return n_text(x, y, t, c); }
static const char *const prem[8] = {"4..1...4...1..4", ".3...2...2...3.", "..3...1.1...3..", "1..3...1...3..1", "....3.....3....", ".2...2...2...2.", "..1...1.1...1..", "4..1...3...1..4"};
static u8 yy; static u8 len(const char *s) { u8 n = 0; while (s[n]) n++; return n; } static u8 width(const char *s) { return len(s) * 5; }
/* coordinates of two figures are one narrow character in the program's own rows (font.c): so here */
static const char *slim(const char *s) { static char b[24]; u8 i = 0; while (*s) { if (s[0] == '1' && s[1] >= '0' && s[1] <= '5') { b[i++] = '[' + s[1] - '0'; s += 2; } else b[i++] = *s++; } b[i] = 0; return b; }
static void right(u8 y, const char *s, u8 c) { n_text(311 - width(s), y, s, c); }
static void rule(void) { g_fill(PANX + 2, yy, SEENW - 2, 1, T_LINE); yy += 4; }
static void hint(u16 x, u8 y, const char *s) { char w[8]; u8 i = 0; while (*s != ' ') w[i++] = *s++; w[i] = 0; x = n_text(x, y, w, T_AMBER); n_text(x, y, s, T_MUTED); }
void v_side(void) { static const u8 gc[5] = {T_GOOD, T_TEXT, T_AMBER, T_ORANGE, T_BAD}; const SamplePos *s = &samplepos[demo_scene]; u8 k, c, from = LAYOUT == 1 ? (s->sel < 4 ? s->sel : 4) : 0; Zone *o = z_begin(&zpanel);
  for (k = 0; k < 2; k++) { u8 y = k * SCOREH; if (!k) g_fill(PANX, y, PANW, SCOREH - 2, T_SEL); g_fill(PANX, y, 1, SCOREH - 2, k ? T_P2 : T_P1); n_text(PANX + PAD, y + 4, k ? "MAGPIE" : "YOU", T_TEXT); right(y + 4, k ? s->theirs : s->mine, T_TEXT);
    if (WIDE) n_text(PANX + PAD + 8 * 5 + 5, y + 4, k ? "8:15" : "9:41", k ? T_MUTED : T_TEXT); else { u16 x = PANX + (k ? SEENW / 2 : 0); if (!k) g_fill(x, 34, SEENW / 2, 9, T_SEL); g_fill(x, 34, 1, 9, k ? T_P2 : T_P1); n_text(x + 3, 35, k ? "8:15" : "9:41", k ? T_MUTED : T_TEXT); } }
  yy = WIDE ? 37 : 46; n_text(PANX + PAD, yy, s->bag, T_MUTED); yy += 9; if (len(s->unseen) <= COLS && WIDE) { n_text(PANX + PAD, yy, s->unseen, T_AMBER); yy += 9; } rule(); g_fill(PANX, yy + (s->sel - from) * ROWH - 1, PANW, ROWH, T_SEL);
  for (k = from; k < (LAYOUT == 1 ? from + 3 : 7); k++) { u8 two = s->second >> k & 1; c = two ? T_MUTED : T_TEXT; g_fill(PANX, yy - 1, 1, ROWH, two ? T_P2 : T_P1); n_text(PANX + PAD, yy, slim(s->play[k]), c); right(yy, s->sc[k], c); yy += ROWH; }
  rule(); n_text(PANX + PAD, yy, s->head, T_AMBER); yy += 9; for (k = 0; k < 5 && yy + 8 <= PANH; k++) { right(yy, s->val[k], gc[s->grade[k]]); n_text(PANX + PAD, yy, slim(s->sim[k]), gc[s->grade[k]]); yy += ROWH; } z_end(o); }
static void hints(void) { static const char *const t[2][4] = {{"A PLACE", "B UNDO", "C SHUFFLE", "START PLAY"}, {"A SIM", "B BACK", "L/R TURN", "U/D PLAY"}}; const char *const *h = t[demo_scene == 2]; Zone *o = z_begin(&zhint);
  if (LAYOUT == 1) { u8 i; for (i = 0; i < 4; i++) hint(PANX + PAD, 187 + 9 * i, h[i]); } else { hint(222, 205, h[0]); hint(222, 214, h[1]); hint(165, 205, h[2]); hint(165, 214, h[3]); } z_end(o); }
static void scene(void) { const SamplePos *s = &samplepos[demo_scene]; u8 r, c, k, i; light = demo_light; v_theme(); sel = 255; for (r = 0; r < 15; r++) for (c = 0; c < 15; c++) { char ch = s->bd[r][c], p = prem[r > 7 ? 14 - r : r][c]; i = r << 4 | c; bon[i] = p == '.' ? 0 : p - '0'; let[0][i] = ch == '.' ? 0 : ch >= 'a' ? (ch - 'a' + 1) | BLANK : ch - '@'; kinds[i] = let[0][i] ? Q_TILE : 0; }
  for (k = 0; k < s->nlast; k++) kinds[s->last[k][0] << 4 | s->last[k][1]] = Q_LAST; for (k = 0; k < s->npend; k++) { i = s->pend[k][0] << 4 | s->pend[k][1]; kinds[i] = Q_PEND; let[0][i] = s->pend[k][2]; }
  k = cur; focus = F_NONE; if (k != 255) v_sq(k); if (s->crow < 15) { cur = s->crow << 4 | s->ccol; down = s->cdown; focus = F_BOARD; } for (k = 0; k < 7; k++) { slot[k] = s->rack[k]; slotused[k] = s->marks >> k & 1; }
  { u8 f = focus; if (s->marks) focus = F_SWAP; v_rack(); focus = f; } v_board(); v_side(); v_msg(s->msg, 1); hints(); }
int main(void) { screen_start(); for (;;) { scene(); demo_go = 0; while (!demo_go) ; } }
