/* The side panel, for all the consoles: scores, history, menus, tracking, the review. screen.h gives its measures. */
#include "app.h"
#include "sim.h"
#include "big.h"
#include "screen.h"
#ifndef CONSOLE_GB
#include "words.c"
#endif
extern const u8 FONT[];
static u16 text(u16 x, u8 y, const char *s, u8 c) { while (*s) { if (*s != ' ' && x < SCRW - 2) g_bits(x, y, FONT + GLYPH(*s - 32), FONTH, c); x += ADV + EXTRA(s); s++; } return x; }
extern u8 full1;
/* t in room pixels, as close as that asks for; t in work RAM, for the Game Boy */
static void packed(u16 x, u8 y, const char *t, u8 room, u8 c) { u8 lv = 0, n; while (t[n = w_fit(t, lv, room)] && lv < 2) lv++; w_draw(x, y, t, n, lv, c); }
static char words[LINEN]; static void keepline(void) { u8 i; for (i = 0; i < LINEN; i++) words[i] = line[i]; }
static u8 rowy; static void row(const char *s, u8 c) { text(PANX + PAD, rowy, s, c); rowy += ROWH; }
/* ---- the panel ---- */
static void clear(u8 y, u8 h, u8 c) { g_fill(PANX, y, PANW, h, c); }
static void rule(void) { g_fill(PANX + 2, rowy, PANW - 4, 1, T_LINE); rowy += ROWH - 5; }
/* 4:59: with room, in the score's line; without, both in a line under the scores, each behind its player's color, and from -10:00 on only the minutes, -12M. It stops at -99:59 */
static u8 clocky; static u8 clocked(void) { return G.timed && !phase && !G.over && side != P_TITLE && side != P_MOVES && (SCRW > 200 || (side != P_MENU && side != P_UNSEEN)); }
static void clock1(u8 who, u16 x, u8 y, u8 c) { s16 v = G.left[who]; u8 m = 0, i, a; s_start(); if (v < 0) { s_ch('-'); v = -v; } while (v >= 60) { v -= 60; m++; } s_num(m, 0); if (!WIDE && ln > 2) s_ch('M'); else { s_ch(':'); s_ch('0' + (u8)v / 10); s_ch('0' + (u8)v % 10); } if (G.left[who] < 60) c = T_BAD; for (i = 0; i < ln; i++) { a = line[i]; if (a == ':' && ADV == 4) x--; g_bits(x, y, FONT + GLYPH(a - 32), FONTH, c); x += a == ':' && ADV == 4 ? 3 : ADV; } }
void v_clocks(void) FAR { u8 p, who, on, y = clocky; u16 x = PANX; if (!clocked()) return; for (p = 0; p < 2; p++) { who = p ? 1 - you : you; on = G.turn == who; if (WIDE) { x = PANX + PAD + 9 * ADV; g_fill(x, y + 1, 7 * ADV, SCOREH - 4, on ? T_SEL : T_PANEL); clock1(who, x, y + (SCOREH - 2 - FONTH) / 2 + 1, on ? T_TEXT : T_MUTED); y += SCOREH; } else { g_fill(x, y, PANW / 2, FONTH + 1, on ? T_SEL : T_PANEL); g_fill(x, y, 1, FONTH + 1, p ? T_P2 : T_P1); clock1(who, x + 2, y + 1, on ? T_TEXT : T_MUTED); x += PANW / 2; } } }
static void scores(void) { u8 p, y = 0; for (p = 0; p < 2; p++) { u8 who = p, y1 = y + (SCOREH - 2 - FONTH) / 2 + 1, r = PANW - PAD - (ADV == 5 ? 2 : 0); clear(y, SCOREH - 2, G.turn == who && !G.over && side != P_MOVES ? T_SEL : T_PANEL); g_fill(PANX, y, 1, SCOREH - 2, p ? T_P2 : T_P1); s_start(); s_num(side == P_MOVES ? shown[who] : G.score[who], 0); r -= ln * ADV; text(PANX + PAD + r + (ADV == 4), y1, line, T_TEXT); s_start(); s_name(p); if (ADV == 4 && WATCHED) { line[6] = line[7]; line[7] = 0; } full1 = 1; packed(PANX + PAD, y1, line, !WIDE && WATCHED ? (ADV == 4 ? 25 : 28) : r - 3, ADV == 4 && WATCHED ? T_MUTED : T_TEXT); full1 = 0;     /* so near its score that it has to be darker there, and gives its gap to it */ y += SCOREH; } clocky = WIDE ? 0 : y; if (clocked()) { v_clocks(); if (!WIDE) y += FONTH + 2; } rowy = y + 3; }
static u8 whose(u8 n) { return (u8)(G.turn ^ ((G.n - n) & 1)); }
static void letters(const u8 *c, u8 col) { u8 i, j, n; s_start(); for (j = 1; j < 28; j++) { i = j == 27 ? 0 : j; for (n = 0; n < c[i]; n++) { if (ln >= COLS) { row(line, col); s_start(); } s_ch(i ? '@' + i : '?'); } } row(line, col); }
static u8 uns[27];
/* the name of play i of the game, its score then in line; in color c, or 0 to see how many rows it takes */
static u8 played(u8 i, u8 c) { u8 mine = whose(i) == you; const Play *p = &G.t[i].p; s_start(); hidden = !mine && !G.over; if (WIDE) s_play(p, 60); else s_word(p, 60); hidden = 0; keepline(); s_start(); s_num(p->score, 0); return w_name(PANX + PAD, rowy, words, PANW - PAD - (ADV == 5 ? 4 : 1) - ln * ADV, PANW - PAD - (ADV == 5 ? 2 : 0), c); }
static void history(void) { u8 i, k, n = clocked() && !WIDE ? HISTN - 1 : HISTN; if (focus == F_BAG) { g_fill(PANX, rowy - 2, PANW, ROWH + 2, T_SEL); g_fill(PANX, rowy - 2, 1, ROWH + 2, T_BLUE); } s_start(); s_num(G.nbag, 0); s_str(" IN BAG"); row(line, focus == F_BAG ? T_TEXT : T_MUTED);
  if (!G.over && unseen(uns) <= COLS) { letters(uns, T_AMBER); n--; } rule();
  /* the newest that have room */
  for (i = G.n; i && (k = played(i - 1, 0)) <= n; i--) n -= k;
  for (; i < G.n; i++) { u8 mine = whose(i) == you, c = mine ? T_TEXT : T_MUTED; k = played(i, c); for (; k; k--) { g_fill(PANX, rowy - 1, 1, ROWH, mine ? T_P1 : T_P2); rowy += ROWH; } text(PANX + PANW - (ADV == 5 ? 1 : -1) - ln * ADV, rowy - ROWH, line, c); } }
static void menu(void) { u8 i; row(mtitle, T_AMBER); rule(); for (i = 0; i < mn; i++) { if (i == msel) { g_fill(PANX, rowy - 2, PANW, ROWH + 2, T_SEL); g_fill(PANX, rowy - 2, 1, ROWH + 2, T_BLUE); } s_start(); s_str(mitem[i]); packed(PANX + PAD, rowy, line, PANW - PAD, i == msel ? T_TEXT : T_MUTED); rowy += MENUH; } }
static void tracking(void) { s_start(); s_num(unseen(uns), 0); s_str(" UNSEEN"); row(line, T_AMBER); rule(); letters(uns, T_TEXT); }
static const u8 gcol[5] = {T_GOOD, T_TEXT, T_AMBER, T_ORANGE, T_BAD};
/* tenths, never below 0; n wide before the point */
static void s_tenth(u16 w, u8 n) { u16 q = w / 10; s_num(q, n); s_ch('.'); s_ch('0' + (u8)(w - q * 10)); }
/* what turn i gave up, 7 wide: winning chances, or points if they are what it is graded by */
static void s_pct(s16 w) { if (w) s_ch('-'); s_tenth(w, 0); s_ch('%'); }
static void s_loss(u8 i) { const Judge *j = &G.j[i]; if ((j->how & J_DECIDED) || (j->how == J_SOLVED && !j->w)) { s_to(COLS - 6); s_eq(-j->p, 6); } else { s_to(COLS - (j->w < 100 ? 5 : j->w < 1000 ? 6 : 7) + !j->w); s_pct(j->w); } }
/* a row of two columns: words, a play's name, then line at the right. The name may take all that line leaves empty before its first figure, or it gets a row more.
   It starts x pixels in, behind the row's number, which is drawn apart: however close the name is set, its square is in the same column in every row */
#define NUM1 8
#define NUM2 13
static void number(u8 n, u8 w, u8 c) { if (!c) return; s_start(); s_num(n, w); text(PANX + PAD, rowy, line, c); }
static u8 both(u8 x, u8 c) { u8 k = 0; while (line[k] == ' ') k++; return w_name(PANX + PAD + x, rowy, words, (line[k] ? k * ADV - 2 : PANW - PAD - 2) - x, PANW - PAD - 2 - x, c); }
static u8 table, simmed, figs;  /* the review: the plays with their simulation in one row; the color of those figures */
static u8 entry(u8 i, u8 c), mistake(u8 i, u8 c);
/* the first line of a list, no less than i, for the chosen one to be in sight in what room is left */
static u8 topline(u8 i, u8 chosen) { u8 y = rowy, k = chosen; for (;;) { y += side == P_MOVES ? entry(k, 0) * ROWH : mistake(k, 0) * ROWH; if (y > PANH) return k + 1; if (k == i) return i; k--; } }
static void chosen(u8 h) { g_fill(PANX, rowy - 1, PANW, h, T_SEL); g_fill(PANX, rowy - 1, 1, h, T_BLUE); }
/* line i of the biggest mistakes: the play's name if there is room for it, what it gave up in line */
static u8 mistake(u8 i, u8 c) { u8 t; s_start(); if (!i) { s_str("WHOLE GAME"); return 1; } t = sum.worst[i - 1]; if (!WIDE) { s_num(t + 1, 2); s_ch(' '); s_loss(t); return 1; } number(t + 1, 2, c); s_start(); s_play(&G.t[t].p, 60); keepline(); s_start(); s_loss(t); return both(NUM2, c); }
static void summary(void) { u8 i; if (!phase) { history(); return; } s_start(); s_name(whom); row(WATCHED ? line : phase == 1 ? "REVIEWING" : "YOUR GAME", T_AMBER); rule(); if (phase == 1) { g_fill(PANX + 4, rowy, PANW - 8, 5, T_LINE); if (todo) g_fill(PANX + 4, rowy, (u16)((PANW - 8) * done) / todo, 5, T_BLUE); rowy += 10; }
  for (i = 0; i < 5; i++) { s_start(); s_str(gradename[i]); s_to(COLS - 3); s_num(sum.count[i], 3); row(line, gcol[i]); } rowy += 2; s_start(); s_str(WIDE ? "WIN% LOST" : "WIN%"); s_to(COLS - 6); s_tenth(sum.w, 4); row(line, T_TEXT); s_start(); s_str(WIDE ? "POINTS LOST" : "PTS"); s_to(COLS - 6); s_eq(sum.lost, 6); row(line, T_TEXT); rowy += 3; rule(); if (phase == 1) return;
  if (WIDE) row("BIGGEST MISTAKES", T_MUTED); else row("WORST", T_MUTED); rowy += 2;
  for (i = topline(0, msel); i <= sum.nworst; i++) { u8 h = mistake(i, 0) * ROWH, c = i ? gcol[grade(sum.worst[i - 1])] : T_TEXT; if (rowy + h > PANH) break; if (i == msel) chosen(h); if (WIDE) mistake(i, c); rowy += h - ROWH; row(line, c); } }
/* the simulation's numbers for a play: how often it wins, and points ahead of the start */
static void sim_line(const Play *p) { u8 i, j; u16 v; s_start(); figs = T_MUTED; j = sim_best(); for (i = 0; i + 1 < sim.arms && !same_play(p, &arm[i]); i++) ; if (!sim.cnt[i]) return; v = (u16)((sim.win[i] << 2) / sim.cnt[i]);
  if (WIDE) s_to(COLS - 11); if (v < 1000 || WIDE) s_tenth(v, WIDE ? 3 : 2); else s_str("100"); s_eq((s16)(sim.eq[i] / (s16)sim.cnt[i]), WIDE ? 6 : COLS - ln); if (i == j) figs = T_AMBER; }
/* line i of the review: 0 the play made, then the best ones. Draws the name in color c, or says how many rows the line takes. In a table the figures are in its last row, else in one of their own */
static const Play *choice(u8 i) { return i ? &best_of(at)->p[i - 1] : &G.t[at].p; }
static u8 entry(u8 i, u8 c) { const Play *p = choice(i); u8 x = 0; if (WIDE && i) { number(i, 0, c); x = NUM1; } s_start(); s_play(p, 60); keepline(); if (table) { sim_line(p); return both(x, c); } return w_name(PANX + PAD + x, rowy, words, PANW - PAD - (ADV == 5) - x, PANW - PAD - (ADV == 5) - x, c) + 1; }
static void moves(void) { const Turn *t = &G.t[at]; u8 i, n = best_of(at)->n, c, h, who = whose(at) == you ? T_P1 : T_P2; const Play *p; simmed = sim.n && sim.arms && sim.turn == at; table = simmed && WIDE;
  s_start(); s_str("TURN "); s_num(at + 1, 0); s_str(WIDE ? " OF " : "/"); s_num(G.n, 0); row(line, WIDE ? T_AMBER : who); s_start(); if (WIDE) s_name(whose(at)); if (simmed) { if (WIDE) s_to(COLS - 10); s_num(sim.n, WIDE ? 4 : 0); s_str(sim.n == 1 ? " ITER" : " ITERS"); } if (ln) row(line, who); rule();
  if (simmed) { s_start(); if (WIDE) { s_str("PLAY"); s_to(COLS - 10); } s_str("WIN%"); s_to(COLS - 2); s_str("EQ"); row(line, T_MUTED); rowy++; }
  if (n > NBEST) n = NBEST;
  for (i = 0; ; ) { h = entry(i, 0) * ROWH; if (i && rowy + h > PANH) break; if (i == best) chosen(h); p = choice(i); c = i && same_play(p, &t->p) ? T_GOOD : T_TEXT; entry(i, c); rowy += h - ROWH;
    if (simmed) { if (!table) sim_line(p); row(line, figs); } else { s_start(); if (WIDE) { s_str("  "); s_num(p->score, 0); s_str(" PTS  EQ "); } else s_num(p->score, COLS - 6); s_eq(p->eq, 6); row(line, T_MUTED); }
    if (!i) { if (t->rank) { u8 g = grade(at); s_start(); s_str(gradename[g]); if (g) { if (!WIDE) { row(line, gcol[g]); s_start(); } s_loss(at); } row(line, gcol[g]); } rowy += 2; rule(); if (!t->rank || !n) break; i = best > 1 ? topline(1, best) : 1; }
    else if (++i > n) break; } }
void v_side(void) FAR { clear(0, PANH, T_PANEL); rowy = 3; if (side != P_TITLE && (WIDE || SCRW > 200 || side != P_MOVES)) scores(); if (side == P_HIST) history(); else if (side == P_MENU) menu(); else if (side == P_UNSEEN) tracking(); else if (side == P_SUM) summary(); else if (side == P_MOVES) moves(); else menu(); }
#ifdef CONSOLE_GB       /* the drawing is in another bank, where these strings are out of sight */
void v_msgs(const char *s, u8 color) BANKED;
void v_msg(const char *s, u8 color) { char *m = words; u8 i; for (i = 0; i < LINEN - 1 && s[i]; i++) m[i] = s[i]; m[i] = 0; msgend = i > 29; hintstale = 1; v_msgs(m, color); }
#endif
