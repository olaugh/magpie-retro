/* The side panel, for all the consoles: scores, history, menus, tracking, the review. screen.h gives its measures. */
#include "app.h"
#include "sim.h"
#ifdef HOST
#include <stdio.h>
#include <stdlib.h>
int cut;
#endif
#include "big.h"
#include "screen.h"
extern const u8 FONT[];
static u16 text(u16 x, u8 y, const char *s, u8 c) { while (*s) { if (*s != ' ' && x < SCRW - 2) g_bits(x, y, FONT + GLYPH(*s - 32), FONTH, c); x += ADV + EXTRA(s); s++; } return x; }
/* text squeezed into w pixels: as it is if it fits, else each letter only as wide as it is drawn, else in thin letters 5 high; cut if even those are too wide */
static const u8 thin[8][6] = {{0x80,0x80,0x80,0x80,0x80,0},{0xC0,0x80,0x80,0x80,0xC0,0},{0xC0,0x80,0xC0,0x80,0xC0,0},{0xC0,0x80,0xC0,0x80,0x80,0},{0x80,0x80,0x80,0x80,0x80,0},{0x40,0x40,0x40,0x40,0x80,0},{0x80,0x80,0x80,0x80,0xC0,0},{0xE0,0x40,0x40,0x40,0x40,0}};
extern const u8 font46[];
static const u8 *glyph(char ch, u8 lv, u8 *sh, u8 *w) { static const char at[9] = "1CEFIJLT"; const u8 *f; u8 i, h = FONTH, m = 0; if (lv == 2) { h = 6; f = font46 + (((u16)(ch - 32) << 2) + ((u16)(ch - 32) << 1)); for (i = 0; i < 8; i++) if (at[i] == ch) { f = thin[i]; break; } } else f = FONT + GLYPH(ch - 32);
  *sh = 0; if (ch == ' ') { *w = lv == 2 ? 1 : 2; return f; } for (i = 0; i < h; i++) m |= f[i]; while (m && !(m & 0x80)) { m <<= 1; (*sh)++; } *w = 0; while (m) { m <<= 1; (*w)++; } return f; }
static u16 wide(const char *t, u8 lv) { u16 n = 0; u8 sh, w; if (!lv) { if (!*t) return 0; while (t[1]) { n += ADV + EXTRA(t); t++; } glyph(*t, 0, &sh, &w); return n + sh + w; } while (*t) { glyph(*t++, lv, &sh, &w); n += w + 1; } return n ? n - 1 : 0; }
static u16 packed(u16 x, u8 y, const char *t, u16 room, u8 c, u8 right) { const char *t0 = t; u8 lv = 0, sh, w, i, h; const u8 *f; static u8 g[8]; u16 n; while ((n = wide(t, lv)) > room && lv < 2) lv++; if (n > room) { static char bare[32]; for (i = 0; *t; t++) if (*t != '(' && *t != ')') bare[i++] = *t; bare[i] = 0; t = bare; n = wide(t, lv); } if (!lv) { text(right ? x + room - n : x, y, t, c); return n; } if (right && n < room) x += room - n; h = lv == 2 ? 6 : FONTH; if (lv == 2 && FONTH == 8) y++;
  n = 0; while (*t) { f = glyph(*t, lv, &sh, &w); if (n + w > room) {
#ifdef HOST
 extern int cut; cut++; if (getenv("CUT")) printf("cut at %s, %d wide, room %d\n", t, wide(t0, lv), room);
#endif
 break; } if (*t != ' ') { for (i = 0; i < h; i++) g[i] = f[i] << sh; g_bits(x + n, y, g, h, c); } n += w + 1; t++; } return n; }
static char words[32]; static void keepline(void) { u8 i; for (i = 0; i < 32; i++) words[i] = line[i]; }
static u8 rowy; static void row(const char *s, u8 c) { text(PANX + PAD, rowy, s, c); rowy += ROWH; }
/* ---- the panel ---- */
static void clear(u8 y, u8 h, u8 c) { g_fill(PANX, y, PANW, h, c); }
static void rule(void) { g_fill(PANX + 2, rowy, PANW - 4, 1, T_LINE); rowy += ROWH - 5; }
/* 4:59: with room, in the score's line; without, both in a line under the scores, each behind its player's color */
static u8 clocky; static u8 clocked(void) { return G.timed && !phase && !G.over && side != P_TITLE && side != P_MOVES && (SCRW > 200 || (side != P_MENU && side != P_UNSEEN)); }
static void clock1(u8 who, u16 x, u8 y, u8 c) { s16 v = G.left[who]; u8 m = 0, i, a; s_start(); if (v < 0) { s_ch('-'); v = -v; } while (v >= 60) { v -= 60; m++; } s_num(m, 0); s_ch(':'); s_ch('0' + (u8)v / 10); s_ch('0' + (u8)v % 10); if (G.left[who] < 60) c = T_BAD; for (i = 0; i < ln; i++) { a = line[i]; if (a == ':' && ADV == 4) x--; g_bits(x, y, FONT + GLYPH(a - 32), FONTH, c); x += a == ':' && ADV == 4 ? 3 : ADV; } }
void v_clocks(void) FAR { u8 p, who, on, y = clocky; u16 x = PANX; if (!clocked()) return; for (p = 0; p < 2; p++) { who = p ? 1 - you : you; on = G.turn == who; if (WIDE) { x = PANX + PAD + 9 * ADV; g_fill(x, y + 1, 7 * ADV, SCOREH - 4, on ? T_SEL : T_PANEL); clock1(who, x, y + (SCOREH - 2 - FONTH) / 2 + 1, on ? T_TEXT : T_MUTED); y += SCOREH; } else { g_fill(x, y, PANW / 2, FONTH + 1, on ? T_SEL : T_PANEL); g_fill(x, y, 1, FONTH + 1, p ? T_P2 : T_P1); clock1(who, x + 2, y + 1, on ? T_TEXT : T_MUTED); x += PANW / 2; } } }
static void scores(void) { u8 p, y = 0; for (p = 0; p < 2; p++) { u8 who = p ? 1 - you : you; clear(y, SCOREH - 2, G.turn == who && !G.over && side != P_MOVES ? T_SEL : T_PANEL); g_fill(PANX, y, 1, SCOREH - 2, p ? T_P2 : T_P1); s_start(); s_str(p ? "MAGPIE" : "YOU"); s_to(COLS - 4); s_num(side == P_MOVES ? shown[who] : G.score[who], 4); text(PANX + PAD, y + (SCOREH - 2 - FONTH) / 2 + 1, line, T_TEXT); y += SCOREH; } clocky = WIDE ? 0 : y; if (clocked()) { v_clocks(); if (!WIDE) y += FONTH + 2; } rowy = y + 3; }
static u8 whose(u8 n) { return (u8)(G.turn ^ ((G.n - n) & 1)); }
static void letters(const u8 *c, u8 col) { u8 i, j, n; s_start(); for (j = 1; j < 28; j++) { i = j == 27 ? 0 : j; for (n = 0; n < c[i]; n++) { if (ln >= COLS) { row(line, col); s_start(); } s_ch(i ? '@' + i : '?'); } } row(line, col); }
static u8 uns[27];
static void history(void) { u8 i, n = clocked() && !WIDE ? HISTN - 1 : HISTN; if (focus == F_BAG) { g_fill(PANX, rowy - 2, PANW, ROWH + 2, T_SEL); g_fill(PANX, rowy - 2, 1, ROWH + 2, T_BLUE); } s_start(); s_num(G.nbag, 0); s_str(" IN BAG"); row(line, focus == F_BAG ? T_TEXT : T_MUTED);
  if (!G.over && unseen(uns) <= COLS) { letters(uns, T_AMBER); n--; } rule(); i = G.n > n ? G.n - n : 0;
  /* whose() before p: SDCC for the Game Boy lost p across the call */
  for (; i < G.n; i++) { u8 mine = whose(i) == you; const Play *p = &G.t[i].p; s_start(); hidden = !mine && !G.over; if (WIDE) s_play(p, 31); else s_word(p, 31); hidden = 0; keepline(); s_start(); s_num(p->score, 0); g_fill(PANX, rowy - 1, 1, ROWH, mine ? T_P1 : T_P2); { u8 c = mine ? T_TEXT : T_MUTED; u16 n = packed(PANX + PAD, rowy, line, PANW - PAD - (ADV == 5 ? 2 : 0), c, 1); packed(PANX + PAD, rowy, words, PANW - PAD - (ADV == 5 ? 5 : 2) - n, c, 0); rowy += ROWH; } } }
static void menu(void) { u8 i; row(mtitle, T_AMBER); rule(); for (i = 0; i < mn; i++) { if (i == msel) { g_fill(PANX, rowy - 2, PANW, ROWH + 2, T_SEL); g_fill(PANX, rowy - 2, 1, ROWH + 2, T_BLUE); } text(PANX + PAD, rowy, mitem[i], i == msel ? T_TEXT : T_MUTED); rowy += MENUH; } }
static void tracking(void) { s_start(); s_num(unseen(uns), 0); s_str(" UNSEEN"); row(line, T_AMBER); rule(); letters(uns, T_TEXT); }
static const u8 gcol[5] = {T_GOOD, T_TEXT, T_AMBER, T_ORANGE, T_BAD};
static void s_eqt(s16 w) { s16 q = w / 10; s_num(q, 4); s_ch('.'); s_ch('0' + (u8)(w - q * 10)); }
/* what turn i gave up, 7 wide: winning chances, or points if they are what it is graded by */
static void s_pct(s16 w) { s16 q = w / 10; if (w) s_ch('-'); s_num(q, 0); s_ch('.'); s_ch('0' + (u8)(w - q * 10)); s_ch('%'); }
static void s_loss(u8 i) { const Judge *j = &G.j[i]; if ((j->how & J_DECIDED) || (j->how == J_SOLVED && !j->w)) { s_to(COLS - 6); s_eq(-j->p, 6); } else { s_to(COLS - (j->w < 100 ? 5 : j->w < 1000 ? 6 : 7) + !j->w); s_pct(j->w); } }
/* how many things h high fit below */
static u8 fits(u8 h) { u8 y = rowy, n = 0; while (y + h <= PANH) { y += h; n++; } return n; }
/* a row of two columns: words, then line at the right. The words may take all that line leaves empty before its first figure */
static void both(u8 cw, u8 c) { u8 k = 0; while (line[k] == ' ') k++; packed(PANX + PAD, rowy, words, (u16)k * ADV - 2, cw, 0); row(line, c); }
static void summary(void) { u8 i; if (!phase) { history(); return; } row(phase == 1 ? "REVIEWING" : "YOUR GAME", T_AMBER); rule(); if (phase == 1) { g_fill(PANX + 4, rowy, PANW - 8, 5, T_LINE); if (todo) g_fill(PANX + 4, rowy, (u16)((PANW - 8) * done) / todo, 5, T_BLUE); rowy += 10; }
  for (i = 0; i < 5; i++) { s_start(); s_str(gradename[i]); s_to(COLS - 3); s_num(sum.count[i], 3); row(line, gcol[i]); } rowy += 2; s_start(); s_str(WIDE ? "WIN% LOST" : "WIN%"); s_to(COLS - 6); s_eqt(sum.w); row(line, T_TEXT); s_start(); s_str(WIDE ? "POINTS LOST" : "PTS"); s_to(COLS - 6); s_eq(sum.lost, 6); row(line, T_TEXT); rowy += 3; rule(); if (phase == 1) return;
  if (WIDE) row("BIGGEST MISTAKES", T_MUTED); else row("WORST", T_MUTED); rowy += 2;
  { u8 n = fits(ROWH); i = msel >= n ? msel - n + 1 : 0; for (; i <= sum.nworst && n; i++, n--) { if (i == msel) { g_fill(PANX, rowy - 1, PANW, ROWH, T_SEL); g_fill(PANX, rowy - 1, 1, ROWH, T_BLUE); } s_start(); if (!i) { row("WHOLE GAME", T_TEXT); continue; } { const Turn *t = &G.t[sum.worst[i - 1]]; s_num(sum.worst[i - 1] + 1, 2); s_ch(' '); if (WIDE) { if (t->p.dir == PASS) s_str("PASS"); else s_play(&t->p, 28); keepline(); s_start(); } { u8 g = gcol[grade(sum.worst[i - 1])]; s_loss(sum.worst[i - 1]); if (WIDE) both(g, g); else row(line, g); } } } } }
/* the simulation's numbers for a play, on the row of its name if there is room: how often it wins, and points ahead of the start */
static void sim_line(const Play *p, u8 cw) { u8 i, j = 0; u16 v; j = sim_best(); for (i = 0; i + 1 < sim.arms && !same_play(p, &arm[i]); i++) ; if (!sim.cnt[i]) { s_start(); if (WIDE) both(cw, cw); else row(line, cw); return; } v = (u16)((sim.win[i] << 2) / sim.cnt[i]);
  s_start(); if (WIDE) s_to(COLS - 11); s_num(v / 10, WIDE ? 3 : 2); if (v < 1000 || WIDE) { s_ch('.'); s_ch('0' + v % 10); } s_eq((s16)(sim.eq[i] / (s16)sim.cnt[i]), WIDE ? 6 : COLS - ln); i = i == j ? T_AMBER : T_MUTED; if (WIDE) both(cw, i); else row(line, i); }
static void moves(void) { const Turn *t = &G.t[at]; Best *b = best_of(at); u8 i, y, h, c, simmed = sim.n && sim.arms && sim.turn == at, table = simmed && WIDE, who = whose(at) == you ? T_P1 : T_P2, last = 0; const Play *p; h = table ? ROWH : ROWH * 2;
  s_start(); s_str("TURN "); s_num(at + 1, 0); s_str(WIDE ? " OF " : "/"); s_num(G.n, 0); row(line, WIDE ? T_AMBER : who); s_start(); if (WIDE) s_str(whose(at) == you ? "YOU" : "MAGPIE"); if (simmed) { if (WIDE) s_to(COLS - 10); s_num(sim.n, WIDE ? 4 : 0); s_str(sim.n == 1 ? " ITER" : " ITERS"); } if (ln) row(line, who); rule();
  if (simmed) { s_start(); if (WIDE) { s_str("PLAY"); s_to(COLS - 10); } s_str("WIN%"); s_to(COLS - 2); s_str("EQ"); row(line, T_MUTED); rowy++; }
  for (i = 0; ; i++) { y = rowy - 1; if (i == best) { g_fill(PANX, y, PANW, h, T_SEL); g_fill(PANX, y, 1, h, T_BLUE); } p = i ? &b->p[i - 1] : &t->p;
    s_start(); if (WIDE && i) { s_num(i, 0); s_ch(' '); } s_play(p, 31); c = i && same_play(p, &t->p) ? T_GOOD : T_TEXT; if (table) keepline(); else { packed(PANX + PAD, rowy, line, PANW - PAD, c, 0); rowy += ROWH; }
    if (simmed) sim_line(p, c); else { s_start(); if (WIDE) { s_str("  "); s_num(p->score, 0); s_str(" PTS  EQ "); } else s_num(p->score, COLS - 6); s_eq(p->eq, 6); row(line, T_MUTED); }
    if (!i) { if (t->rank) { u8 g = grade(at); s_start(); s_str(gradename[g]); if (g) { if (!WIDE) { row(line, gcol[g]); s_start(); } s_loss(at); } row(line, gcol[g]); } rowy += 2; rule(); if (!t->rank) break; last = fits(h); if (best > last) { i = best - last; last = best; } }
    if (i >= b->n || i >= NBEST || i >= last) break; } }
void v_side(void) FAR { clear(0, PANH, T_PANEL); rowy = 3; if (side != P_TITLE && (WIDE || SCRW > 200 || side != P_MOVES)) scores(); if (side == P_HIST) history(); else if (side == P_MENU) menu(); else if (side == P_UNSEEN) tracking(); else if (side == P_SUM) summary(); else if (side == P_MOVES) moves(); else menu(); }
#ifdef CONSOLE_GB       /* the drawing is in another bank, where these strings are out of sight */
void v_msgs(const char *s, u8 color) BANKED;
void v_msg(const char *s, u8 color) { static char m[42]; u8 i; for (i = 0; i < 41 && s[i]; i++) m[i] = s[i]; m[i] = 0; msgend = i > 29; hintstale = 1; v_msgs(m, color); }
#endif
