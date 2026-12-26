/* What the desktop game shows beside the drawing library's board: the panel, the message, the move box, the hints. After common/panel.c and hint.c, but measured by the
   layout table, with keys instead of buttons, and everything on it can be clicked */
#include "desk.h"
#define L lay
#define TX (L->panx + L->pad)
#define TW (L->panw - L->pad - MARGIN)               /* room for text */
#define COLS (u8)(TW / L->adv)
#define BAR (L->adv / 5 + 1)
#define LOWS (L->fh == 8 ? 0 : 1)               /* rows of a line above its letters */
/* ---- text that has to fit ---- */
static u16 tight(const char *s) { return g_tight(0, 0, s, 0, 0); }
/* how many letters of s stand in the panel's width */
static u8 fits(const char *s) { static char b[2]; u16 n = 0; u8 i; for (i = 0; s[i]; i++) { b[0] = s[i]; n += g_width(b); if (n > TW + L->adv - L->text->w) break; } return i; }
/* s in at most room pixels: as it is, else each letter only as wide as it is drawn, else without the parentheses. right: at the right end. Returns its width */
static u16 fit(u16 x, u16 y, const char *s, u16 room, u8 c, u8 right) { static char bare[32]; u16 n = g_width(s); u8 i;
  if (n <= room + (L->adv - L->text->w)) { g_text(right ? x + room - n : x, y, s, c); return n; } n = tight(s); if (n > room) { const char *t = s; for (i = 0; *t; t++) if (*t != '(' && *t != ')') bare[i++] = *t; bare[i] = 0; s = bare; n = tight(s); if (n > room) { cuts = 1; cutroom = room; for (i = 0; i < 32 && s[i]; i++) cutword[i] = s[i]; cutword[i] = 0; } } if (right && n < room) x += room - n;
  g_tight(x, y, s, c, 1); return n; }
static char words[32]; static void keep(void) { u8 i; for (i = 0; i < 32; i++) words[i] = line[i]; }

/* ---- the rows of the panel ---- */
static u16 rowy; static void row(const char *s, u8 c) { fit(TX, rowy, s, TW, c, 0); rowy += L->rowh; }
static void rule(void) { g_fill(L->panx + 2, rowy + L->rowh / 4 - 1, L->panw - 4, 1, T_LINE); rowy += L->rowh / 2; }
static void gap(void) { rowy += L->rowh / 4; }
/* words at the left, line at the right end: the words may have all that the line leaves */
static void both(u8 cw, u8 c) { u8 k = 0; u16 n; while (line[k] == ' ') k++; n = line[k] ? g_width(line + k) : 0; if (n) fit(TX, rowy, line + k, TW, c, 1); fit(TX, rowy, words, TW - n - (n ? L->adv / 2 : 0), cw, 0); rowy += L->rowh; }

/* ---- scores and clocks ---- */
static const char *named(u8 p) { static char b[] = "MAGPIE  "; if (!WATCHED) return p ? "MAGPIE" : "YOU"; b[7] = '1' + p; return b; }
static u8 clocked(void) { return G.timed && !phase && !G.over && (side == P_HIST || side == P_MENU || side == P_UNSEEN || side == P_KEYS || side == P_LETTERS); }
static u8 onscreen(void) { return !ingame ? 0 : side == P_HIST || side == P_MENU || side == P_UNSEEN || side == P_SUM || (side == P_MOVES && L->h == 400); }
void v_clocks(void) { u8 p, i; if (!clocked() || !onscreen()) return; for (p = 0; p < 2; p++) { u8 who = p, on = G.turn == who, c = on ? T_TEXT : T_MUTED; u16 y = p * L->scoreh, x = TX + 8 * L->adv + (WATCHED ? L->adv : 0); s16 v = G.left[who]; static char t[8]; i = 0; if (v < 0) { t[i++] = '-'; v = -v; } if (v >= 6000) v = 5999; { u16 m = (u16)v / 60, s = (u16)v % 60; if (m > 9) t[i++] = '0' + m / 10; t[i++] = '0' + m % 10; t[i++] = ':'; t[i++] = '0' + s / 10; t[i++] = '0' + s % 10; } while (i < 6) t[i++] = ' '; t[i] = 0;
    if (G.left[who] < 60) c = T_BAD; g_fill(x, y + 1, 6 * L->adv, L->scoreh - 4, on ? T_SEL : T_PANEL); g_text(x, y + (L->scoreh - 2 - L->fh + 1) / 2, t, c); } }
static void scores(void) { u8 p; for (p = 0; p < 2; p++) { u8 who = p, on = G.turn == who && !G.over && !phase; u16 y = p * L->scoreh, ty = y + (L->scoreh - 2 - L->fh + 1) / 2; if (on) g_fill(L->panx, y, L->panw, L->scoreh - 2, T_SEL); g_fill(L->panx, y, BAR, L->scoreh - 2, p ? T_P2 : T_P1); g_text(TX, ty, named(who), T_TEXT); s_start(); s_num(side == P_MOVES ? shown[who] : G.score[who], 0); fit(TX, ty, line, TW, T_TEXT, 1); }
  v_clocks(); rowy = 2 * L->scoreh + L->rowh / 4; }

/* ---- the pages ---- */
static u8 uns[27];
static void letters(const u8 *c, u8 col) { u8 i, j, n; s_start(); for (j = 1; j < 28; j++) { i = j == 27 ? 0 : j; for (n = 0; n < c[i]; n++) { if (ln >= COLS) { row(line, col); s_start(); } s_ch(i ? '@' + i : '?'); } } row(line, col); }
/* turn i of the history: its play in line, its score in fig; how many lines it takes */
static char fig[20];
static void figure(void) { u8 i; for (i = 0; (fig[i] = line[i]) != 0; i++) ; }
static u8 turnline(u8 i) { const Play *p = &G.t[i].p; s_start(); s_num(p->score, 0); figure(); s_start(); hidden = mover(i) != 0 && !G.over && !WATCHED; s_play(p, 31); hidden = 0; return g_play(0, "", 0, line, fig, 0, 0, 0, 0); }
static void history(void) { u8 i, n; u16 room; s_start(); s_num(G.nbag, 0); s_str(" IN BAG"); row(line, T_MUTED); if (!G.over) { unseen(uns); letters(uns, T_AMBER); } rule(); room = rowy < L->panh ? L->panh - rowy : 0; for (i = G.n; i; i--) { n = turnline(i - 1) * L->rowh; if (n > room) break; room -= n; } if (histsel != 255 && histsel < i) i = histsel;
  for (; i < G.n; i++) { u8 me = mover(i) == 0, c = me || WATCHED ? T_TEXT : T_MUTED; n = turnline(i); if (rowy + n * L->rowh > L->panh) break; if (i == histsel) g_fill(L->panx, rowy - LOWS, L->panw, n * L->rowh, T_SEL); g_fill(L->panx, rowy - LOWS, BAR, n * L->rowh, me ? T_P1 : T_P2); zone(0, L->panx, rowy, L->panw, n * L->rowh, ITEM + i); g_play(rowy, "", 0, line, fig, c, c, 0, n); rowy += n * L->rowh; } }
static u16 menuy; void v_item(u8 i) { rowy = menuy + i * L->menuh; g_fill(L->panx, rowy - 1, L->panw, L->fh + 2, i == msel ? T_SEL : T_PANEL); if (i == msel) g_fill(L->panx, rowy - 1, BAR, L->fh + 2, T_BLUE); fit(TX, rowy, item[i], TW, i == msel ? T_TEXT : T_MUTED, 0); }
static void menu(void) { u8 i; row(mtitle, T_AMBER); rule(); gap(); menuy = rowy; for (i = 0; i < mn; i++) { zone(0, L->panx, menuy + i * L->menuh - 1, L->panw, L->menuh, ITEM + i); v_item(i); } rowy = menuy + mn * L->menuh; }
static void tracking(void) { u8 i, j, n, k = 0, per = COLS / 5; s_start(); s_num(unseen(uns), 0); s_str(" UNSEEN"); row(line, T_AMBER); rule(); for (j = 1; j < 28; j++) { u16 x = TX + k * 5 * L->adv; i = j == 27 ? 0 : j; n = uns[i]; s_start(); s_ch(i ? '@' + i : '?'); g_text(x, rowy, line, T_TEXT); s_start(); if (n) s_num(n, 0); else s_ch('-'); g_text(x + 2 * L->adv, rowy, line, T_TEXT); if (++k == per || j == 27) { rowy += L->rowh; k = 0; } } }
static void alphabet(void) { u8 i, per = COLS >= 24 ? 6 : 5; u16 w = L->panw / per, h = L->rowh * 2 - L->rowh / 4; row("THE BLANK IS", T_AMBER); rule(); gap(); for (i = 0; i < 26; i++) { u16 x = L->panx + (i % per) * w, y = rowy + (i / per) * h; g_fill(x + 2, y, w - 4, h - 3, T_SEL); g_char(x + (w - L->adv) / 2, y + (h - 3 - L->fh + 1) / 2, L->text, 'A' + i, T_TEXT); zone(0, x, y, w, h, LETTER + 1 + i); } }
/* the help: a line that starts with ~ is a heading, a tab parts a key from what it does; the rest is broken where it must */
static const char *const help_[PAGES][20] = {{"~HOW TO MOVE", "CLICK A SQUARE, OR PRESS AN ARROW KEY, AND TYPE. TAB TURNS THE ARROW.", "OR CLICK A TILE, THEN A SQUARE. OR DRAG IT.", "OR JUST TYPE THE MOVE:", " 8D WORD\tACROSS", " H8 WORD\tDOWN", " ex ABC\tEXCHANGE", " pass\t", "SHIFT AND A LETTER USES THE BLANK.", 0},
  {"~KEYS", "ENTER\tPLAY", "ESC\tTAKE BACK", "SPACE\tSKIP", "F2\tEXCHANGE", "F10\tMENU", "CTRL J\tMIX RACK", "CTRL K\tSORT IT", "CTRL { |\tMOVE TILE", "CTRL B F\tLOOK BACK", "CTRL S\tSAVE", "CTRL P\tPAUSE", "CTRL N\tNEW GAME", "CTRL Q\tQUIT", "CTRL ,\tOPTIONS", "~THE REVIEW", "CTRL M\tSIMULATE", "CTRL E\tENDGAME", 0},
  {"~MAGPIE VS MAGPIE", "SPACE\tPAUSE", "ENTER\tONE STEP", "CTRL B F\tLOOK BACK", "F10\tPACE", "~THE SUMMARY", "ENTER\tLOOK", "TAB\tOTHER SIDE", "CTRL M\tSIM MORE", 0}};
static void para(const char *s, u8 c) { u8 i, k; while (*s) { while (*s == ' ') s++; if (!*s) break; i = fits(s); if (s[i]) { for (k = i; k && s[k] != ' '; k--) ; if (k) i = k; } for (k = 0; k < i; k++) line[k] = s[k]; line[i] = 0; row(line, c); s += i; } }
static void keys(void) { const char *const *p = help_[page]; for (; *p; p++) { const char *s = *p; u8 i, k; if (*s == '~') { if (p != help_[page]) gap(); row(s + 1, T_AMBER); rule(); continue; } for (i = 0; s[i] && s[i] != '\t'; i++) ; if (!s[i]) { para(s, T_TEXT); if (L->fh > 8) gap(); continue; } s_start(); for (k = 0; k < i; k++) s_ch(s[k]); g_text(TX, rowy, line, T_TEXT); s_start(); s_str(s + i + 1); fit(TX + 9 * L->adv, rowy, line, TW - 9 * L->adv, T_MUTED, 0); rowy += L->rowh; } }
u16 loaded, toload; static u16 barx; static void loadbar(void) { u16 w = L->panw - 2 * L->pad, n = toload ? (u16)((u32)w * loaded / toload) : 0; if (n > w) n = w; if (n > barx) { g_fill(TX + barx, 3 * L->rowh + L->rowh / 2, n - barx, L->rowh, T_BLUE); barx = n; } }
static void loading(void) { row("MAGPIE", T_AMBER); rule(); row(lexname[lex], T_MUTED); g_fill(TX, 3 * L->rowh + L->rowh / 2, L->panw - 2 * L->pad, L->rowh, T_LINE); barx = 0; }
void v_load(u32 n) { loaded = (u16)(n >> 10); if (side == P_LOAD) loadbar(); }

/* ---- the review ---- */
static const u8 gcol[5] = {T_GOOD, T_TEXT, T_AMBER, T_ORANGE, T_BAD};
static void s_10(s16 w) { s_num(w / 10, 0); s_ch('.'); s_ch('0' + (u8)(w % 10)); }
/* what turn i gave up: winning chances, or points if they are what it is graded by */
static void s_loss(u8 i) { const Judge *j = &G.j[i]; if ((j->how & J_DECIDED) || (j->how == J_SOLVED && !j->w)) s_eq(-j->p, 0); else { if (j->w) s_ch('-'); s_10(j->w); s_ch('%'); } }
static void lines(const char *s, u8 c) { u8 i; for (i = 0; s[i]; i++) words[i] = s[i]; words[i] = 0; both(c, c); }
/* The rule over the figures is a bar while there is simulating to do: how much of it is done, 255 no bar. In the summary, of all the turns' samples together */
static u16 barpart(u16 w) { u32 a = 0, b = 0; u16 n, k; u8 i; if (side == P_MOVES) { if (!is_simming()) return 0xFFFF; a = sim.n; b = simto; if (!b) for (b = 25; b <= a; b += b) ; }     /* without end: to the next mark */
  else { if (phase != 2 || passed || !simper()) return 0xFFFF; for (i = 0; i < G.n; i++) if (ours(i) && G.t[i].rank && G.j[i].how != J_SOLVED) { k = simwant(i); n = thinking && sim.turn == i && sim.n > simhas(i) ? sim.n : simhas(i); a += n < k ? n : k; b += k; } if (a >= b) return 0xFFFF; }
  return a >= b ? w : (u16)(a * w / b); }
static u16 bary, barwas;
static void bar_at(u16 y, u16 p) { u16 h = 1 + (L->h == 400); if (p == 0xFFFF) p = 0; g_fill(L->panx + 2 + p, y, L->panw - 4 - p, 1, T_LINE); if (p) g_fill(L->panx + 2, y - 1, p, h + 1, T_BLUE); }
void v_bar(void) { u16 p; if (side != P_SUM || phase != 2) return; p = barpart(L->panw - 4); if (p == barwas) return; barwas = p; g_fill(L->panx + 2, bary - 1, L->panw - 4, 3, T_PANEL); bar_at(bary, p); }
static void simrule(void) { bary = rowy + L->rowh / 4 - 1; barwas = barpart(L->panw - 4); bar_at(bary, barwas); rowy += L->rowh / 2; }
/* line i of the worst turns: its play in line, its loss in fig; its height */
static u8 rankw; static u16 worst(u8 i) { u8 k; if (!i) return L->rowh; k = sum.worst[i - 1]; s_start(); s_loss(k); figure(); s_start(); s_play(&G.t[k].p, 31); return g_play(0, "", rankw, line, fig, 0, 0, PL_SMALL, 0) * g_playh(PL_SMALL); }
static void summary(void) { u8 i; u16 h, room; if (phase == 4) { history(); return; } row(phase == 1 ? "ANALYZING" : WATCHED ? named(you) : "YOUR GAME", T_AMBER); simrule(); if (phase == 1) { g_fill(TX, rowy, L->panw - 2 * L->pad, L->rowh / 2, T_LINE); if (todo) g_fill(TX, rowy, (u16)((L->panw - 2 * L->pad) * done) / todo, L->rowh / 2, T_BLUE); rowy += L->rowh; }
  for (i = 0; i < 5; i++) { s_start(); s_num(sum.count[i], 0); lines(gradename[i], gcol[i]); } gap(); s_start(); s_10(sum.w); lines("WIN% LOST", T_TEXT); s_start(); s_eq(sum.lost, 0); lines("POINTS LOST", T_TEXT); rule(); if (phase == 1) return;
  rankw = 1; for (h = L->rowh, i = 0; i < sum.nworst; i++) if (sum.worst[i] > 8) rankw = 2; for (i = 1; i <= sum.nworst; i++) h += worst(i); if (rowy + h + L->rowh <= L->panh) row(sum.nworst ? "BIGGEST MISTAKES" : "NO MISTAKES", T_MUTED);
  room = L->panh > rowy ? L->panh - rowy : 0; for (i = msel; ; i--) { h = worst(i); if (h > room) { i++; break; } room -= h; if (!i) break; } if (i > msel) i = msel;
  for (; i <= sum.nworst; i++) { u8 g, low = L->adv == 5; u16 y; char num[4]; h = worst(i); if (rowy + h > L->panh) break; zone(0, L->panx, rowy, L->panw, h, ITEM + i); y = rowy - (low && i ? 0 : LOWS); if (i == msel) { g_fill(L->panx, y, L->panw, h, T_SEL); g_fill(L->panx, y, BAR, h, T_BLUE); } if (!i) { row("ALL TURNS", T_TEXT); continue; }
    g = sum.worst[i - 1] + 1; if (g > 9) { num[0] = '0' + g / 10; num[1] = '0' + g % 10; num[2] = 0; } else { num[0] = '0' + g; num[1] = 0; } g = gcol[grade(sum.worst[i - 1])]; g_play(rowy + low, num, rankw, line, fig, g, g, PL_SMALL, h / g_playh(PL_SMALL)); rowy += h; } }
/* The page of one turn. While a simulation goes on it is gone through after every sample, and only the lines that have changed are drawn: each has a sum of what is on it */
static u8 part, nrow; static u32 sums[24], psum; static u16 pagetop, pageend; static u8 pagew;
static void h8(u8 v) { psum = (psum << 5) + psum + v; } static void hs(const char *s) { while (*s) h8((u8)*s++); h8(0); }
static u8 fresh(u16 y, u16 h) { u8 i = nrow < 23 ? nrow++ : 23; u32 v; h8((u8)y); h8((u8)h); v = psum; psum = 5381; if (part && sums[i] == v) return 0; sums[i] = v; if (part) g_fill(L->panx, y, L->panw, h, T_PANEL); return 1; }
static void pairrow(u8 cw, u8 c) { hs(words); hs(line); h8(cw); h8(c); if (fresh(rowy - LOWS, L->rowh)) both(cw, c); else rowy += L->rowh; }
/* the simulation's numbers for a play: how often it wins, and points ahead of the start */
static u8 simof(const Play *p) { u8 i; for (i = 0; i + 1 < sim.arms && !same_play(p, &arm[i]); i++) ; return i; }
static u16 won(u8 k) { return (u16)((sim.win[k] << 2) / sim.cnt[k]); }
static s16 gained(u8 k) { return (s16)(sim.eq[k] / (s16)sim.cnt[k]); }
static u8 simmed, simtop;
/* The list's order: with a simulation by its winning chances, ties by points. best, the arms and what is kept go by a play's number, which never changes: only where it is shown does */
u8 ord[NBEST];
void order(void) { const Best *b = best_of(at); u16 key[NBEST], w; s16 eq[NBEST], e; u8 i, j, k, n = b->n > NBEST ? NBEST : b->n, table = sim.n && sim.arms && sim.turn == at; for (i = 0; i < n; i++) { w = 0; e = 0; if (table && sim.cnt[k = simof(&b->p[i])]) { w = won(k) + 1; e = gained(k); }
    for (j = i; j && (w > key[j - 1] || (w == key[j - 1] && w && e > eq[j - 1])); j--) { key[j] = key[j - 1]; eq[j] = eq[j - 1]; ord[j] = ord[j - 1]; } key[j] = w; eq[j] = e; ord[j] = i + 1; } }
/* how far the play made is from the first of the list, by the very figures shown; without a simulation what the review found. The grade's word goes by the review's own figure, which trusts a short simulation less */
static s16 gapw, gape;
static void gaps(void) { const Judge *j = &G.j[at]; const Best *b = best_of(at); u8 k, m = sim.judged; gapw = -j->w; gape = -j->p; if (!simmed || j->how == J_SOLVED || !b->n || m >= sim.arms || !sim.cnt[m]) return; k = simof(&b->p[ord[0] - 1]); if (!sim.cnt[k]) return; gapw = (s16)won(m) - (s16)won(k); gape = gained(m) - gained(k); }
static void s_gaps(void) { s_start(); if (gapw) s_ch(gapw < 0 ? '-' : '+'); s_10(gapw < 0 ? -gapw : gapw); if (!simmed || G.j[at].how == J_SOLVED) s_ch('%'); s_ch('\t'); if (gape > 0) s_ch('+'); s_eq(gape, 0); }
static void figured(void) { u8 i, n = 0, tab = 0; figure(); for (i = 0; fig[i]; i++) { n += tab; if (fig[i] == '\t') tab = 1; } if (n > play_eqw) play_eqw = n; }
static void figures(const Play *p) { s_start(); if (simmed) { u8 k = simof(p); if (!sim.cnt[k]) s_str("-\t"); else { s_10((s16)won(k)); s_ch('\t'); s_eq(gained(k), 0); } } else { s_num(p->score, 0); s_ch('\t'); if (G.t[at].rank && p->eq > -8000) s_eq(p->eq, 0); } figured(); }
/* a play of the list and its figures, one line where they have the room, else two. Its height; draw 0: only that */
static u16 entry(u8 i, u8 draw) { const Turn *t = &G.t[at]; const Play *p = i ? &best_of(at)->p[i - 1] : &t->p; u8 n, low = g_playh(PL_SMALL) == PLAYH, c, cf; u16 h, y = rowy - (low ? 0 : LOWS); figures(p); s_start(); s_play(p, 31); n = g_play(0, "", 0, line, fig, 0, 0, PL_SMALL, 0); h = n * g_playh(PL_SMALL); if (!draw) return h;
  zone(0, L->panx, rowy, L->panw, h, ITEM + i); c = i && same_play(p, &t->p) ? T_GOOD : T_TEXT; cf = simmed && simof(p) == simtop ? T_AMBER : T_MUTED; hs(line); hs(fig); h8(c); h8(cf); h8(i == best); h8(play_eqw); if (fresh(y, h)) { if (i == best) { g_fill(L->panx, y, L->panw, h, T_SEL); g_fill(L->panx, y, BAR, h, T_BLUE); } g_play(rowy + low, "", 0, line, fig, c, cf, PL_SMALL, n); } rowy += h; return h; }
static void moves(void) { const Turn *t = &G.t[at]; Best *b = best_of(at); u8 i, n = b->n > NBEST ? NBEST : b->n, me = mover(at) == 0, h = g_playh(PL_SMALL), low = h == PLAYH, g; u16 need; const char *head; simmed = sim.n && sim.arms && sim.turn == at; nrow = 0; psum = 5381; if (!t->rank) n = 0; if (n) order(); gapw = gape = 0; if (t->rank) gaps(); if (simmed) simtop = sim_best();
  s_start(); s_str("TURN "); s_num(at + 1, 0); s_str(COLS > 18 ? " OF " : "/"); s_num(G.n, 0); keep(); s_start(); s_str(named(!me)); pairrow(T_AMBER, vid.bpp == 1 ? T_TEXT : me ? T_P1 : T_P2);
  if (simmed || is_simming()) { s_start(); s_num(sim.n, 0); s_str(sim.n == 1 ? " ITER" : " ITERS"); keep(); s_start(); s_num(sim.plies, 0); s_str(sim.plies == 1 ? " PLY" : " PLIES"); pairrow(T_TEXT, T_MUTED); } need = barpart(L->panw - 4); h8((u8)need); h8((u8)(need >> 8)); if (fresh(rowy - LOWS, L->rowh / 2)) simrule(); else rowy += L->rowh / 2;
  play_eqw = part ? pagew : L->adv == 5 ? 4 : 5; for (i = 0; i <= n; i++) figures(i ? &b->p[i - 1] : &t->p); g = t->rank ? grade(at) : 0; if (g) { s_gaps(); figured(); }
  /* figures of four columns: with one more between the two, unless a word would lose its place in the line by it */
  if (!part && play_eqw == 4) { play_eqw = 5; for (i = 0; i <= n; i++) if (entry(i, 0) > h) { play_eqw = 4; break; } } pagew = play_eqw;
  head = simmed ? "WIN%\tEQ" : t->rank ? "PTS\tEQ" : "PTS\t"; hs(head); h8(play_eqw); if (fresh(rowy - (low ? 0 : LOWS), h)) g_play(rowy + low, "", 0, "PLAY", head, T_MUTED, T_MUTED, PL_SMALL, 1); rowy += h; entry(0, 1); if (low) { if (part) g_fill(L->panx, rowy, L->panw, 1, T_PANEL); rowy++; }
  if (t->rank) { u8 c = gcol[g]; if (g) s_gaps(); else s_start(); hs(line); h8(g); h8(play_eqw); if (fresh(rowy - (low ? 0 : LOWS), h)) { figure(); g_grade(rowy + low, gradename[g], fig, c, gapw < 0 ? c : T_TEXT, gape < 0 ? c : T_TEXT, PL_SMALL); } rowy += h; } if (fresh(rowy - LOWS, L->rowh / 2)) rule(); else rowy += L->rowh / 2;
  /* from which play on, so that the one looked at is seen */
  i = 0; if (best && n) { for (i = 0; i < n - 1 && ord[i] != best; i++) ; for (need = 0; ; i--) { need += entry(ord[i], 0); if (rowy + need > L->panh) { i++; break; } if (!i) break; } if (i >= n) i = n - 1; } for (; i < n && rowy + entry(ord[i], 0) <= L->panh; i++) entry(ord[i], 1);
  if (part && rowy < pageend) g_fill(L->panx, rowy - (low ? 0 : LOWS), L->panw, pageend - rowy, T_PANEL); pageend = rowy; }
void v_sims(void) { if (side != P_MOVES) return; part = 1; zones_off(0); rowy = pagetop; moves(); part = 0; }
void v_side(void) { zones_off(0); g_fill(L->panx, 0, L->panw, L->panh, T_PANEL); rowy = L->rowh / 4 + 1; if (onscreen()) scores(); pagetop = rowy;
  if (side == P_HIST) history(); else if (side == P_MENU) menu(); else if (side == P_UNSEEN) tracking(); else if (side == P_SUM) summary(); else if (side == P_MOVES) moves(); else if (side == P_KEYS) keys(); else if (side == P_LETTERS) alphabet(); else if (side == P_LOAD) loading(); else menu(); }

/* ---- under the panel: the message, two lines, and the hints, which take the second one if they need it and it is free ---- */
u8 hintstale = 1;
#define MY (L->panh + (L->fh > 8 ? 3 : 0))
static char msg[64]; static u8 msgc, msgr = 1, hintup; static u16 mendx, mendy; static u8 dots;       /* msgr: how many lines the message has; hintup: the hints begin on its second line */
void v_msg(const char *s, u8 color) { static const u8 cc[4] = {T_TEXT, T_GOOD, T_BAD, T_MUTED}; u8 i, k, r = 0; const char *t; for (i = 0; i < 63 && s[i]; i++) msg[i] = s[i]; msg[i] = 0; msgc = color; i = msg[fits(msg)] ? 2 : 1; g_fill(L->panx, L->panh, L->panw, MY - L->panh + (hintup && i == 1 ? 1 : 2) * L->rowh, T_BG); if (i != msgr) hintstale = 1; if (i == 2) hintup = 0; msgr = i; mendx = TX; mendy = MY; t = msg;
  while (*t && r < 2) { i = fits(t); if (t[i] && !r) for (k = i; k; k--) if (t[k] == ' ') { i = k; break; } for (k = 0; k < i; k++) line[k] = t[k]; line[i] = 0; if (r && t[i]) { const char *q = t; for (k = 0; q[k] && k < 31; k++) line[k] = q[k]; line[k] = 0; fit(TX, MY + L->rowh, line, TW, cc[color], 0); break; } g_text(TX, MY + r * L->rowh, line, cc[color]); mendx = TX + g_width(line); mendy = MY + r * L->rowh; t += i; while (*t == ' ') t++; r++; } dots = 0; }
/* while the engine works: dots after the message come and go, twice a second or so */
void v_work(void) { static u8 n; u8 w = 3 * L->adv; u16 x = mendx + L->adv / 2; if (!thinking) { dots = n = 0; return; } if (++n < 5) return; n = 0; if (x + w > L->w) return; if (dots == 3) { g_fill(x, mendy, w, L->fh, T_BG); dots = 0; } else { g_char(x + dots * L->adv, mendy, L->text, '.', T_MUTED); dots++; } }
u8 msgend, inopt, saving; static u16 hx, hy, pair;
/* a hint: the key, what it does, and the code that a click on it gives */
static void put(const char *key, const char *does, u16 code) { u16 n = g_width(key) + (*does ? L->adv + g_width(does) : 0) , x; if (hx > TX && hx + n + pair > L->w - MARGIN + L->adv - L->text->w) { hx = TX; hy += L->rowh; } if (hy + L->fh > L->h) return; x = g_text(hx, hy, key, T_AMBER); if (*does) x = g_text(x + L->adv, hy, does, T_MUTED); zone(1, hx - 1, hy, x - hx + 1, L->rowh, code); pair = 0; hx = x + (does[0] || code == ITEM ? 2 * L->adv : L->adv); }
#define HINTY (MY + (hintup ? 1 : 2) * L->rowh)
void v_hint(void) { static u8 was; static u8 wasp, wasa, wasm; u8 s, m = hold | pace << 1 | (u8)(passed << 3) | (u8)(whom << 4) | (u8)((side == P_MOVES && sim.turn == at && sim.arms && sim.n) << 5); static const Layout *wasl;
  s = saving ? 0 : thinking ? is_simming() || side == P_SUM ? 1 : side == P_HIST ? WATCHED ? 19 : 2 : 3 : asking ? 4 : side == P_TITLE ? 5 : side == P_MENU ? 6 : side == P_KEYS ? 7 : side == P_UNSEEN ? 8 : side == P_MOVES ? at < G.n && G.t[at].rank ? 9 : 10 : side == P_SUM ? phase == 4 ? 11 : phase == 1 ? 3 : 12 : side == P_LOAD ? 13 : WATCHED && !G.over ? histsel != 255 ? 21 : 20 : focus == F_SWAP && !boxed ? 14 : boxn || np ? np && arrow ? 15 : 16 : arrow ? 17 : 18;
  if (!hintstale && s == was && wasp == page && wasa == light && wasl == L && wasm == m) return; hintstale = 0; was = s; wasp = page; wasa = light; wasl = L; wasm = m; if (msgr == 1) { hy = MY + L->rowh; g_fill(L->panx, hy, L->panw, L->h - hy, T_BG); }
  hintup = msgr == 1 && MY + 3 * L->rowh + L->fh > L->h; zones_off(1); hx = TX; hy = HINTY; g_fill(L->panx, hy, L->panw, L->h - hy, T_BG);
  switch (s) { case 1: put("ESC", "STOP", K_ESC); break; case 2: put("ESC", "MOVE NOW", K_ESC); break; case 3: put("ESC", "STOP", K_ESC); break; case 4: put("ESC", "CANCEL", K_ESC); break;
    case 5: put("ENTER", "CHOOSE", K_ENTER); pair = 7 * L->adv; put("}", "", K68_UP); put("~", "MOVE", K68_DOWN); break; case 6: put("ENTER", "CHOOSE", K_ENTER); put("ESC", "BACK", K_ESC); break; case 7: put("ENTER", "MORE", K_ENTER); put("ESC", "BACK", K_ESC); break; case 8: put("ESC", "BACK", K_ESC); break;
    case 9: put("ENTER", sim.turn == at && sim.arms && sim.n ? "MORE" : "SIM", K_ENTER); put("ESC", "BACK", K_ESC); pair = 7 * L->adv; put("{", "", K68_LEFT); put("|", "TURN", K68_RIGHT); if (COLS > 20) { pair = 7 * L->adv; put("}", "", K68_UP); put("~", "PLAY", K68_DOWN); } break; case 10: put("ENTER", "ANALYZE", K_ENTER); put("ESC", "BACK", K_ESC); pair = 7 * L->adv; put("{", "", K68_LEFT); put("|", "TURN", K68_RIGHT); break;
    case 11: put("ENTER", "REVIEW", K_ENTER); break; case 12: put("ENTER", "LOOK", K_ENTER); put("F10", "MENU", K68_F1 + 9); if (WATCHED) put("TAB", whom ? "MAGPIE 1" : "MAGPIE 2", K_TAB); if (passed) put("CTRL M", "MORE", CTRL('M')); break; case 14: put("ENTER", "DONE", K_ENTER); put("ESC", "CANCEL", K_ESC); break;
    case 15: put("ENTER", "PLAY", K_ENTER); put("ESC", "CLEAR", K_ESC); put("SPACE", "SKIP", ' '); break; case 16: put("ENTER", "PLAY", K_ENTER); put("ESC", "CLEAR", K_ESC); put("F10", "MENU", K68_F1 + 9); break; case 17: put("TAB", "TURN", K_TAB); put("ESC", "CANCEL", K_ESC); put("F10", "MENU", K68_F1 + 9); break;
    case 19: put("SPACE", hold ? "GO ON" : "PAUSE", ' '); put("ESC", "MOVE NOW", K_ESC); break; case 21: put("ESC", "BACK", K_ESC); put("CTRL B", "BEFORE", CTRL('B')); break;
    case 20: if (pace == PACE_STEP) put("SPACE", "NEXT PLAY", ' '); else { put("SPACE", hold ? "GO ON" : "PAUSE", ' '); put("ENTER", "STEP", K_ENTER); } put("F10", "MENU", K68_F1 + 9); break;
    case 18: put("F10", "MENU", K68_F1 + 9); put("F1", "HELP", K68_F1); put("F2", "EXCHANGE", K68_F1 + 1); break; default: ; } }

/* ---- the move box, at the right of the rack ---- */
void v_box(void) { u16 x = L->rx + 7 * L->rp + (L->w == 640 ? 8 : 1), w = L->panx - x - (L->w == 640 ? 10 : 4), y = L->ry, ty = y + (L->rh - L->fh + 1) / 2, cx; u8 c = C_TWL; const char *s = box;
  if (side == P_TITLE || side == P_LOAD || phase || G.over || (ingame && WATCHED)) { g_fill(x, y, w + 2, L->rh, C_BG); return; } g_fill(x, y, w, L->rh, C_EMPTY); g_fill(x, y, w, 1, C_GRAY); g_fill(x, y + L->rh - 1, w, 1, C_GRAY); g_fill(x, y, 1, L->rh, C_GRAY); g_fill(x + w - 1, y, 1, L->rh, C_GRAY);
  if (!boxn && focus != F_NONE) { s = L->w == 640 ? "TYPE A MOVE" : "YOUR MOVE"; c = C_GRAY; } if (focus == F_NONE) s = ""; cx = x + 4 + (caret && !boxn && focus != F_NONE ? L->adv : 0); { u16 n, room = x + w - 3 - cx - L->adv; while (tight(s) > room) s++; n = fit(cx, ty, s, room, c, 0); if (caret && focus != F_NONE) g_fill(boxn ? cx + n + 1 : x + 4, ty + L->fh - 1, L->adv - 2, 1 + (L->h == 400), C_AMBER); } }
void v_gap(u8 i, u8 on) { u16 g = L->rp - L->rw, w = g > 3 ? 3 : g, x = L->rx + i * L->rp - g + (g - w) / 2; g_fill(x, L->ry, w, L->rh, on ? C_AMBER : C_BG); }

/* ---- the board and the rack, only what has changed ---- */
static u16 was[225], wasr[7];
void v_sq(u8 i) { u8 r = i >> 4, c = i & 15, t = look(i), f = arrow && cur == i ? D_CUR | (down ? D_DOWN : 0) : 0, k = kind; u16 v; if (c == 15 || r == 15) return; if (aim() == i) f = D_AIM; v = (u16)t | (u16)k << 8 | (u16)f << 11 | 0x8000; if (was[r * 15 + c] == v) return; was[r * 15 + c] = v; d_square(r, c, t, k, bon[i], f); }
static void opts(void) { u8 o = (nolabels ? D_NOLABELS : 0) | (nopoints ? D_NOPOINTS : 0) | (smallblanks ? D_SMALL : 0); if (o != d_opt) { u8 i; for (i = 0; i < 225; i++) was[i] = 0; for (i = 0; i < 7; i++) wasr[i] = 0; d_opt = o; } }
void v_board(void) { u8 r, c; opts(); for (r = 0; r < 15; r++) for (c = 0; c < 15; c++) v_sq(r << 4 | c); }
void v_rack(void) { u8 i, t, f; u16 v; opts(); for (i = 0; i < 7; i++) { f = 0; t = slot[i]; if (slotused[i]) { if (focus == F_SWAP) f = R_MARK; else t = 255; } if (sel == i && t != 255) f |= R_SEL; v = (u16)t | (u16)f << 8 | 0x8000; if (v == wasr[i]) continue; wasr[i] = v; d_rack(i, t, f); } }
void v_all(void) { u8 i; for (i = 0; i < 225; i++) was[i] = 0; for (i = 0; i < 7; i++) wasr[i] = 0; g_fill(0, 0, L->panx, L->h, C_BG); g_fill(L->panx, 0, L->panw, L->h, T_BG); d_coords(); v_board(); v_rack(); v_side(); v_box(); v_msg(msg, msgc); hintstale = 1; v_hint(); }
void v_theme(void) { d_theme(light); v_all(); }
