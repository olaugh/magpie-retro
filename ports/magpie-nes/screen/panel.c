/* The panel on the NES: common/panel.c said again for letters as wide as they are and for this screen's two layouts: playing, a narrow column beside the board;
   looking back, the board small and a table of 104 points. Nothing is ever cut: what is too long for its line takes two */
#include "nes.h"
#include "sim.h"
#ifdef DICT_CSW24
#define LEXNAME "CSW24"
#else
#define LEXNAME "NWL23"
#endif
static u8 y, ny; static char words[32]; static u8 uns[27];
#define L (view ? STUDYX : PLAYX)
static void keepline(void) { u8 i; for (i = 0; i < 32; i++) words[i] = line[i]; }
static const char *num(s16 v) { s_start(); s_num(v, 0); return line; }
static void rule(void) { g_fill(L, y, ENDX + 1 - L, 1, X_LINE); y += 4; }
static void band(u8 y0, u8 h) { g_fill(L - 2, y0, ENDX + 5 - L, h, X_SEL); }
static void row(const char *s, u8 c) { txt(L, y, s, c); y += 10; }
/* words at the left and s at the right of the same line, if there is room to xr. If not: in the narrow column the words have the line, or two, to themselves; looking back, the numbers stay beside
   the square, so that every row of the table begins with both, and the letters hang below. With draw 0 only counts the lines. ny: the line of the numbers */
static u8 both(const char *s, u8 xr, u8 cw, u8 c, u8 draw, u8 pitch) { u8 w = wid(words), n = 1, i, k, all = ENDX + 1 - L; char h;
  ny = y; if (w + 4 + wid(s) > xr + 1 - L) { n = 2; for (i = 0; words[i] && words[i] != ' '; i++) ; if (view && words[i] && wid(words + i + 1) <= all - 8) { if (draw) { words[i] = 0; txt(L, y, words, cw); words[i] = ' '; rtxt(xr, y, s, c); txt(L + 8, y + pitch, words + i + 1, cw); y += pitch << 1; } return n; }
    if (w > all) { for (i = 0, k = 3; words[i]; i++) { k += font7w[(u8)(words[i] - 32)]; if (k > all) break; } h = words[i]; words[i] = 0; if (draw) { k = txt(L, y, words, cw); txt(k, y, "-", cw); } words[i] = h; if (draw) { y += pitch; txt(L, y, words + i, cw); } } else if (draw) { txt(L, y, words, cw); y += pitch; } } else if (draw) txt(L, y, words, cw);
  if (draw) { ny = y; rtxt(xr, y, s, c); y += pitch; } return n; }

/* ---- scores: two digits' strokes, the largest thing on the panel. Playing: above it, with the clocks; looking back: under the small board */
static void big(u8 xr, u8 y0, s16 v, u8 c) { const char *s = num(v); u8 n = 0; while (s[n]) n++; xr += 2; xr -= (n << 2) + (n << 1); while (*s) { g_bits(xr, y0, fontbig + (u8)((*s == '-' ? 10 : *s - '0') * 9), 9, c); xr += 6; s++; } }
u8 clocked(void) { return G.timed && !phase && !G.over && !view && side != P_TITLE; }
static void clock1(u8 who, u8 y0, u8 on) { s16 v = G.left[who]; u8 m = 0, c = on ? X_STEXT : X_QUIET; s_start(); if (v < 0) { s_ch('-'); v = -v; } while (v >= 60) { v -= 60; m++; } s_num(m, 0); s_ch(':'); s_ch('0' + (u8)v / 10); s_ch('0' + (u8)v % 10); txt(PLAYX, y0, line, c); }
void v_clocks(void) { u8 p, who, y0, on; if (!clocked()) return; for (p = 0; p < 2; p++) { who = p ? 1 - you : you; y0 = PANY + 11 + (p ? 22 : 0); on = G.turn == who; g_fill(PLAYX, y0, 25, 7, on ? X_SEL : X_PAGE); clock1(who, y0, on); } if (busyv) flush(); }
static void scores(void) { u8 p, who, on, y0, c = clocked(); s16 v; for (p = 0; p < 2; p++) { who = p ? 1 - you : you; v = view && side == P_MOVES ? shown[who] : G.score[who];
    if (view) { u8 x = p ? 80 : 16; on = side == P_MOVES && at < G.n && (u8)(G.turn ^ ((G.n - at) & 1)) == who; g_fill(x - 2, SY + 125, 60, 25, on ? X_SEL : X_PAGE); txt(x, SY + 127, p ? "MAGPIE" : "YOU", on ? X_STEXT : X_QUIET); s_start(); g_fill(x, SY + 138, 40, 9, on ? X_SEL : X_PAGE); { u8 n = 0; const char *s = num(v); while (s[n]) n++; big(x + n * 6 - 2, SY + 138, v, on ? X_STEXT : X_TEXT); } continue; }
    on = !G.over && G.turn == who; y0 = PANY + (p ? 22 : 0); if (on) band(y0 - 1, 20); txt(PLAYX, c ? y0 + 1 : y0 + 5, p ? "MAGPIE" : "YOU", on ? X_STEXT : X_QUIET); if (c) clock1(who, y0 + 11, on); big(ENDX, y0 + 5, v, on ? X_STEXT : X_TEXT); }
  if (!view) y = PANY + 44; }

/* ---- playing */
static void letters(const u8 *c) { u8 i, j, n, x = L; char s[2]; s[1] = 0; for (j = 1; j < 28; j++) { i = j == 27 ? 0 : j; s[0] = i ? '@' + i : '?'; if (!c[i]) continue; n = c[i] * font7w[(u8)(s[0] - 32)] - 1; if (x > L && x + n > ENDX + 1) { x = L; y += 10; } for (n = 0; n < c[i]; n++) { if (x + wid(s) > ENDX + 1) { x = L; y += 10; } x = txt(x, y, s, X_TEXT); } x += 2; } y += 10; }
static u8 whose(u8 n) { return (u8)(G.turn ^ ((G.n - n) & 1)); }
static u8 playrow(u8 i, u8 draw) { u8 mine = whose(i) == you, c = mine ? X_TEXT : X_QUIET; const Play *p = &G.t[i].p; s_start(); hidden = !mine && !G.over; s_word(p, 31); hidden = 0; keepline(); return both(num(p->score), ENDX, c, c, draw, 9); }
static void history(void) { u8 i, n, k; if (focus == F_BAG) band(y - 2, 11); s_start(); s_num(G.nbag, 0); s_str(" IN BAG"); row(line, focus == F_BAG ? X_STEXT : X_QUIET); if (!G.over && unseen(uns) <= 9) letters(uns); rule();
  n = 0; k = y; while (k + 9 <= PANEND + 1) { k += 9; n++; } for (i = G.n; i; i--) { k = playrow(i - 1, 0); if (k > n) break; n -= k; } for (; i < G.n; i++) playrow(i, 1); }
/* a menu in which only the bar has moved has two lines to draw. was: how many lines it has, 0 if something else was drawn since */
u8 menuwas; static u8 selwas, menuy; static const char *oldt, *olditem[10];
static void item(u8 i) { u8 y0 = menuy + 12 * i; if (i == msel) band(y0 - 2, 11); else g_fill(L - 2, y0 - 2, ENDX + 5 - L, 11, X_PAGE); txt(L, y0, mitem[i], i == msel ? X_STEXT : X_QUIET); }
static u8 moved(void) { u8 i; if ((side != P_MENU && side != P_TITLE) || menuwas != mn || oldt != mtitle) return 0; for (i = 0; i < mn; i++) if (olditem[i] != mitem[i]) return 0; if (selwas != msel) { item(selwas); item(msel); selwas = msel; } return 1; }
static void menu(void) { u8 i; row(mtitle, X_TEXT); rule(); menuy = ++y; for (i = 0; i < mn; i++) { item(i); olditem[i] = mitem[i]; } y += 12 * mn; menuwas = mn; selwas = msel; oldt = mtitle;
  if (side == P_TITLE && !inopt) { y += 3; rule(); y += 3; row("CROSSWORD", X_QUIET); row("GAME", X_QUIET); row(LEXNAME, X_TEXT); } }
static void tracking(void) { s_start(); s_num(unseen(uns), 0); s_str(" UNSEEN"); row(line, X_TEXT); rule(); y++; letters(uns); }

/* ---- looking back */
static const u8 gcol[5] = {X_GOOD, X_TEXT, X_TEXT, X_WARN, X_BAD};
static void s_ten(s16 w) { s16 q = w / 10; s_num(q, 0); s_ch('.'); s_ch('0' + (u8)(w - q * 10)); }
/* a grade by its name. The light theme has one red and one blue that can be read: there the best and the worst are light letters on a band */
static void gname(u8 g) { u8 c = gcol[g]; if (light && (!g || g == 4)) { g_fill(L - 2, y - 1, wid(gradename[g]) + 4, 9, c); c = X_FACE; } txt(L, y, gradename[g], c); }
/* what turn i gave up: winning chances, or points if it is graded by them */
static void loss(u8 i) { const Judge *j = &G.j[i]; s_start(); if ((j->how & J_DECIDED) || (j->how == J_SOLVED && !j->w)) { s_eq(-j->p, 0); return; } if (j->w) s_ch('-'); s_ten(j->w); s_ch('%'); }
static void summary(void) { u8 i; row(phase == 1 ? "REVIEWING" : "YOUR GAME", X_TEXT); rule(); if (phase == 1 && done) { g_fill(L, y - 4, (u16)(104 * done) / todo, 2, X_TEXT); }
  y = 32; for (i = 0; i < 5; i++) { gname(i); rtxt(ENDX, y, num(sum.count[i]), sum.count[i] ? X_TEXT : X_QUIET); y += 12; }     /* 12 apart from 32: no two of them in one cell, so each may have its color */
  y += 4; txt(L, y, "WIN% LOST", X_TEXT); s_start(); s_ten(sum.w); rtxt(ENDX, y, line, X_TEXT); y += 10; txt(L, y, "POINTS LOST", X_TEXT); s_start(); s_eq(sum.lost, 0); rtxt(ENDX, y, line, X_TEXT); y += 11; rule(); if (phase == 1) return;
  row("BIGGEST MISTAKES", X_QUIET); y++; for (i = 0; i <= sum.nworst; i++) { u8 c = i == msel ? X_STEXT : X_TEXT, q = i == msel ? X_STEXT : X_QUIET, y0 = y, n; s_start(); if (!i) { s_str("WHOLE GAME"); keepline(); s_start(); } else { const Turn *t = &G.t[sum.worst[i - 1]]; s_play(&t->p, 28); keepline(); loss(sum.worst[i - 1]); }
    if (i == msel) { n = both(line, ENDX, c, c, 0, 10); band(y0 - 2, n == 2 ? 21 : 11); } both(line, ENDX, c, q, 1, 10); } }
/* the table: play, points, chance of winning, equity, each number under its header's end */
#define XPTS 203
#define XWIN 226
static void moves(void) { const Turn *t = &G.t[at]; Best *b = best_of(at); u8 i, j, k, c, q, n, simmed = sim.n && sim.arms && sim.turn == at; const Play *p; u16 v; static char eq[10], win[8];
  s_start(); if (at >= G.n) { row("THE END", X_TEXT); rule(); return; } s_str("TURN "); s_num(at + 1, 0); s_str(" OF "); s_num(G.n, 0); txt(L, y, line, X_TEXT); rtxt(ENDX, y, whose(at) == you ? "YOU" : "MAGPIE", X_QUIET);
  y = 24; if (t->rank) { u8 g = grade(at); gname(g); if (g) { loss(at); rtxt(ENDX, y, line, gcol[g]); } } else txt(L, y, "NOT ANALYZED", X_QUIET); y = 34; rule();
  txt(L, y, "PLAY", X_QUIET); rtxt(XPTS, y, "PTS", X_QUIET); if (simmed) rtxt(XWIN, y, "WIN%", X_QUIET); rtxt(ENDX, y, "EQ", X_QUIET); y += 12; j = simmed ? sim_best() : 255;
  for (i = 0; ; i++) { p = i ? &b->p[i - 1] : &t->p; s_start(); s_play(p, 31); keepline(); win[0] = eq[0] = 0; k = 255;
    if (simmed) { for (k = 0; k + 1 < sim.arms && !same_play(p, &arm[k]); k++) ; if (sim.cnt[k]) { v = (u16)((sim.win[k] << 2) / sim.cnt[k]); s_start(); s_ten(v); for (n = 0; (win[n] = line[n]) != 0; n++) ; s_start(); s_eq((s16)(sim.eq[k] / (s16)sim.cnt[k]), 0); for (n = 0; (eq[n] = line[n]) != 0; n++) ; } } else { s_start(); s_eq(p->eq, 0); for (n = 0; (eq[n] = line[n]) != 0; n++) ; }
    num(p->score); if (i == best) { n = both(line, XPTS, 0, 0, 0, 10); band(y - 2, n == 2 ? 21 : 11); } c = i == best ? X_STEXT : X_TEXT; q = i == best || k == j ? c : X_QUIET;
    both(line, XPTS, c, q, 1, 10); if (simmed) rtxt(XWIN, ny, win, q); rtxt(ENDX, ny, eq, q);
    if (!i) { if (!t->rank) break; y++; rule(); y++; } if (i >= b->n || i >= NBEST) break; }
  y++; if (simmed) { rule(); s_start(); s_num(sim.n, 0); s_str(sim.n == 1 ? " ITER" : " ITERS"); txt(L, y, line, X_TEXT); s_start(); s_num(sim.plies, 0); s_str(sim.plies == 1 ? " PLY" : " PLIES"); rtxt(ENDX, y, line, X_QUIET); } }

void v_side(void) { if (fresh()) return; if (moved()) return; menuwas = 0; scr_whole((L - 2) >> 3);      /* all of it is seen at once */
  g_fill(L - 2, PANY - 1, ENDX + 5 - L, PANEND + 3 - PANY, X_PAGE); y = PANY;
  if (side == P_TITLE) { menu(); return; }
  if (view) { scores(); y = PANY; if (side == P_MENU) menu(); else if (side == P_MOVES) moves(); else summary(); if (busyv) flush(); return; }
  scores(); if (side == P_MENU) menu(); else if (side == P_UNSEEN) tracking(); else history(); if (busyv) flush(); }
