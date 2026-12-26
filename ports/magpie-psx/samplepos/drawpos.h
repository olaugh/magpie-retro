/* A real game's position on a screen: board, rack, the panel as the program draws it, a message and the hints. Included by each machine's test/demo.c after its own headers; which position: demo_scene, 0 to SAMPLES - 1 */
#include "samplepos.h"
u8 demo_scene;
static const char *const prem[8] = {"4..1...4...1..4", ".3...2...2...3.", "..3...1.1...3..", "1..3...1...3..1", "....3.....3....", ".2...2...2...2.", "..1...1.1...1..", "4..1...3...1..4"};
static u16 yy;
static u8 len(const char *s) { u8 n = 0; while (s[n]) n++; return n; }
static void row(const char *s, u8 c) { g_text(vid.l->panx + vid.l->pad, yy, s, c); yy += vid.l->rowh; }
static void rule(void) { const Layout *l = vid.l; g_fill(l->panx + 2, yy, l->panw - 4, l->sh >= 40 ? 2 : 1, T_LINE); yy += l->rowh / 2; }
static void right(u16 y, const char *s, u8 c) { const Layout *l = vid.l; g_text(l->panx + l->panw - len(s) * l->adv - l->pad / 2, y, s, c); }
static void hint(u16 x, u16 y, const char *s) { const Layout *l = vid.l; u8 c = T_AMBER; for (; *s; s++, x += l->adv) if (*s == ' ') c = T_MUTED; else g_char(x, y, l->text, *s, c); }
void demo(void) {
  static const u8 gc[5] = {T_GOOD, T_TEXT, T_AMBER, T_ORANGE, T_BAD}; static const char *const keys[2][4] = {{"ENTER PLAY", "SPACE SKIP", "ESC CLEAR", "F10 MENU"}, {"DOWN NEXT", "ESC CLOSE", "UP BACK", "F10 MENU"}};
  const Layout *l = vid.l; const SamplePos *s = &samplepos[demo_scene]; u8 r, c, k, up = l->fh == 8; u16 half = l->panx + l->pad + l->adv * 11; const char *const *h = keys[s->crow > 14];
  g_fill(0, 0, l->w, l->h, C_BG); g_fill(l->panx, 0, l->panw, l->h, T_BG); d_coords();
  for (r = 0; r < 15; r++) for (c = 0; c < 15; c++) { char ch = s->bd[r][c], p = prem[r > 7 ? 14 - r : r][c]; u8 t = ch == '.' ? 0 : ch >= 'a' ? (ch - 'a' + 1) | BLANK : ch - '@', kind = t ? Q_TILE : 0;
      for (k = 0; k < s->nlast; k++) if (s->last[k][0] == r && s->last[k][1] == c) kind = Q_LAST;
      for (k = 0; k < s->npend; k++) if (s->pend[k][0] == r && s->pend[k][1] == c) { kind = Q_PEND; t = s->pend[k][2]; }
      d_square(r, c, t, kind, p == '.' ? 0 : p - '0', r == s->crow && c == s->ccol ? D_CUR | (s->cdown ? D_DOWN : 0) : 0); }
  for (k = 0; k < 7; k++) d_rack(k, s->rack[k], s->marks >> k & 1 ? R_MARK : 0);
  g_fill(l->panx, 0, l->panw, l->panh, T_PANEL);
  for (k = 0; k < 2; k++) { u16 y = k * l->scoreh, ty = y + (l->scoreh - 2 - l->fh) / 2 + up; g_fill(l->panx, y, l->panw, l->scoreh - 2, k ? T_PANEL : T_SEL); g_fill(l->panx, y, l->adv / 5 + 1, l->scoreh - 2, k ? T_P2 : T_P1); g_text(l->panx + l->pad, ty, k ? "MAGPIE" : "YOU", T_TEXT); g_text(l->panx + l->pad + 8 * l->adv, ty, k ? "8:15" : "9:41", k ? T_MUTED : T_TEXT); right(ty, k ? s->theirs : s->mine, T_TEXT); }
  yy = 2 * l->scoreh + l->rowh / 4; row(s->bag, T_MUTED); if (l->pad + len(s->unseen) * l->adv <= l->panw) row(s->unseen, T_AMBER); rule();
  { u16 y = yy + s->sel * l->rowh - up; g_fill(l->panx, y, l->panw, l->rowh, T_SEL); }    /* first, so that no row's letters are cut by it */
  for (k = 0; k < 7; k++) { u8 two = s->second >> k & 1; u16 y = yy; c = two ? T_MUTED : T_TEXT; g_fill(l->panx, y - up, l->adv / 5 + 1, l->rowh, two ? T_P2 : T_P1); row(s->play[k], c); right(y, s->sc[k], c); }
  rule(); row(s->head, T_AMBER); for (k = 0; k < 5 && yy + l->rowh <= l->panh; k++) { right(yy, s->val[k], gc[s->grade[k]]); row(s->sim[k], gc[s->grade[k]]); }
  yy = l->panh + 1; row(s->msg, T_GOOD); yy = l->h - 2 * l->rowh;
  for (k = 0; k < 4; k += 2) { hint(l->panx + l->pad, yy, h[k]); if (l->cols > 20) hint(half, yy, h[k + 1]); yy += l->rowh; }
}
