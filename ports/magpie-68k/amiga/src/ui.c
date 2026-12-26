/* What is seen: the board and the rack, square by square where something changed, and the panel's lines */
#include "play.h"
const char *msg = ""; u8 msgcol; char msgbuf[64]; u8 sumtop;
void say(const char *s, u8 color) { msg = s; msgcol = color; }
/* ---- text ---- */
static u8 slen(const char *s) { u8 n = 0; while (s[n]) n++; return n; }
void num(char *b, s16 v) { char t[6]; u8 n = 0; u16 u = v < 0 ? -v : v; if (v < 0) *b++ = '-'; do t[n++] = '0' + u % 10; while (u /= 10); while (n) *b++ = t[--n]; *b = 0; }
static void tenths(char *b, s16 v) { if (v < 0) { *b++ = '-'; v = -v; } num(b, v / 10); while (*b) b++; *b++ = '.'; *b++ = '0' + v % 10; *b = 0; }
void eqs(char *b, s16 e) { static const char t[8] = {'0', '1', '3', '4', '5', '6', '8', '9'}; s16 a = e < 0 ? -e : e; if (e < 0) *b++ = '-'; num(b, a >> 3); while (*b) b++; *b++ = '.'; *b++ = t[a & 7]; *b = 0; }
u8 play_text(char *b, const Play *p, u8 parens) { u8 i, q, t, r = p->sq >> 4, c = p->sq & 15, in = 0, n = 0;
  if (p->dir == PASS) { b[0] = 'P'; b[1] = 'A'; b[2] = b[3] = 'S'; b[4] = 0; return 4; }
  if (p->dir == EXCHANGE) { b[n++] = 'e'; b[n++] = 'x'; b[n++] = ' '; if (hidden) { b[n++] = '0' + p->n; b[n] = 0; return n; } for (i = 0; i < p->n; i++) b[n++] = p->t[i] ? '@' + p->t[i] : '?'; b[n] = 0; return n; }
  if (p->dir == DOWN) b[n++] = 'A' + c; b[n++] = r >= 9 ? '[' + (r - 9) : '1' + r; if (p->dir == ACROSS) b[n++] = 'A' + c; b[n++] = ' ';
  q = p->sq; for (i = 0; i < p->len; i++) { t = p->t[i]; if (!t) { if (!in && parens) { b[n++] = '('; in = 1; } t = let[0][q]; } else if (in) { b[n++] = ')'; in = 0; } b[n++] = (t & BLANK ? '`' : '@') + (t & 31); q += p->dir ? 16 : 1; } if (in) b[n++] = ')'; b[n] = 0; return n + (r >= 9); }
/* ---- board and rack ---- */
static u16 sqwas[225]; static u8 rkwas[7][2], caretwas = 255; static u8 fresh = 1;
extern u8 dragsq, dragcaret, dragslot;  /* the square under a tile being dragged, the gap, and the place it comes from; 255 none */
static void board(void) { u8 i = 0, r, c; u16 *w = sqwas; if (nolabels) d_opt |= D_NOLABELS; else d_opt &= ~D_NOLABELS; if (nopoints) d_opt |= D_NOPOINTS; else d_opt &= ~D_NOPOINTS; if (upper) d_opt &= ~D_LOWER; else d_opt |= D_LOWER;
  for (r = 0; r < 15; r++) for (c = 0; c < 15; c++, i++, w++) { u8 q = r << 4 | c, t = look(q), f = 0; u16 v; if (arrow && q == cur && !t) f = D_CUR | (down ? D_DOWN : 0); if (i == dragsq) f = t ? D_CUR : D_OUT; v = (u16)t << 8 | kind << 4 | f; if (!fresh && v == *w) continue; *w = v; d_square(r, c, t, kind, bon[q], f); } }
static void rack(void) { u8 i; for (i = 0; i < 7; i++) { u8 t = slot[i], f = 0; if (focus == F_SWAP) { if (slotused[i]) f = R_MARK; } else if (slotused[i]) t = 255; if (i == held || i == dragslot) f |= R_SEL; if (!fresh && rkwas[i][0] == t && rkwas[i][1] == f) continue; rkwas[i][0] = t; rkwas[i][1] = f; d_rack(i, t, f); }
  if (dragcaret != caretwas) { if (caretwas != 255 && !fresh) d_caret(caretwas, 0); if (dragcaret != 255) d_caret(dragcaret, 1); caretwas = dragcaret; } }
/* ---- the panel ---- */
#define BOT (gr - 6)            /* the move box, two lines of message, three of hints */
static const u8 gcol[5] = {T_GOOD, T_TEXT, T_AMBER, T_ORANGE, T_BAD};
static u8 clocked(void) { return G.timed && !phase && !G.over && side != P_TITLE && side != P_MOVES; }
static void clock_text(char *b, s16 v) { u8 s; if (v < 0) { *b++ = '-'; v = -v; } num(b, v / 60); while (*b) b++; s = v % 60; *b++ = ':'; *b++ = '0' + s / 10; *b++ = '0' + s % 10; *b = 0; }
static void scores(void) { u8 p; char b[12]; for (p = 0; p < 2; p++) { u8 who = p ? 1 - you : you, on = side == P_MOVES ? at < G.n && mover(at) == who : WATCHED && phase ? who == whom : !G.over && G.turn == who; g_clear(p, p + 1, on ? B_SEL : B_PANEL); g_line(p, on ? B_SEL : B_PANEL, p ? T_P2 : T_P1); g_put(p, 0, who_is(who), T_TEXT);
    if (clocked()) { clock_text(b, G.left[who]); g_put(p, (WATCHED ? 15 : 13) - slen(b), b, G.left[who] < 60 ? T_BAD : on ? T_TEXT : T_MUTED); } num(b, side == P_MOVES ? shown[who] : G.score[who]); g_right(p, b, T_TEXT); } }
static void letters(u8 r, u8 end, const u8 *c, u8 col) { u8 i, j, n, k = 0; char b[2]; b[1] = 0; for (j = 1; j < 28; j++) { i = j == 27 ? 0 : j; for (n = c[i]; n; n--) { b[0] = i ? '@' + i : '?'; g_put(r, k, b, col); if (++k == gc) { k = 0; if (++r == end) return; } } } }
static u8 uns[27];
/* the lines a play needs with its figure: two only if the word does not fit in one. cols: what play_text said; where the letters fit as they are nothing has to be measured */
static u8 tall(const char *rank, u8 rw, const char *b, u8 cols, const char *s) { return (rw ? rw + 1 : 0) + cols + 4 + slen(s) <= gc ? 1 : g_play(0, rank, rw, b, s, 0, 0, 0, 0); }
static u8 made(u8 i, char *b, char *s) { u8 n; num(s, G.t[i].p.score); hidden = mover(i) != you && !G.over && !WATCHED; n = play_text(b, &G.t[i].p, 1); hidden = 0; return tall("", 0, b, n, s); }
static void history(void) { u8 i, n, h, r = 2; char b[40], s[8]; num(b, G.nbag); i = slen(b); g_put(r, g_put(r, 0, b, T_MUTED) + 1, "IN BAG", T_MUTED); g_hot(r, 0, gc - 1, EV_UNSEEN); r++; if (!G.over && unseen(uns) <= gc) { letters(r, r + 1, uns, T_AMBER); r++; } g_rule(r - 1);
  n = BOT - r; for (i = G.n; i && (h = made(i - 1, b, s)) <= n; i--) n -= h;
  for (; i < G.n; i++) { u8 me = mover(i) == you, c = me || WATCHED ? T_TEXT : T_MUTED; h = made(i, b, s); g_prow(r, "", 0, b, s, c, c, h); for (; h; h--, r++) { g_line(r, B_PANEL, me ? T_P1 : T_P2); g_hot(r, 0, gc - 1, EV_ITEM + i); } } }
/* the title's own choices have no heading */
static void menu(u8 r) { u8 i; if (*mtitle) { g_put(r, 0, mtitle, T_AMBER); g_rule(r++); } if (r + mn < BOT) r++; for (i = 0; i < mn; i++, r++) { g_line(r, i == msel ? B_SEL : B_PANEL, i == msel ? T_BLUE : 0); g_put(r, 0, mitem[i], i == msel ? T_TEXT : T_MUTED); g_hot(r, 0, gc - 1, EV_ITEM + i); } }
static void title(void) { g_put(0, 0, "MAGPIE", T_TEXT); g_rule(1);
  if (prog) { g_put(3, 0, probad ? "CANNOT START" : "LOADING", probad ? T_BAD : T_TEXT); if (!probad && lex < 2) g_put(3, 8, lexname[lex], T_TEXT); if (toload) g_bar(4, (u8)(loaded * 200 / toload), 200); return; } if (mn) menu(2); }
static void tracking(void) { char b[8]; u8 n = unseen(uns), v = uns[1] + uns[5] + uns[9] + uns[15] + uns[21], r = 2; num(b, n); g_put(r, g_put(r, 0, b, T_AMBER) + 1, "UNSEEN", T_AMBER); g_rule(r); r += 1; letters(r, BOT, uns, T_TEXT); r += (n + gc - 1) / gc; if (r + 2 < BOT) { r++; num(b, v); g_put(r, g_put(r, 0, b, T_MUTED) + 1, "VOWELS", T_MUTED); r++; num(b, n - v - uns[0]); g_put(r, g_put(r, 0, b, T_MUTED) + 1, "CONSONANTS", T_MUTED); r++; num(b, uns[0]); if (r < BOT) g_put(r, g_put(r, 0, b, T_MUTED) + 1, uns[0] == 1 ? "BLANK" : "BLANKS", T_MUTED); } }
static const char *const keyhelp[3][18] = {
 {"CLICK A SQUARE, OR", "ARROWS|MOVE ARROW", "TAB|TURN ARROW", "LETTERS|LAY TILES", "SHIFT+E|BLANK AS E", "?|ASK BLANK", "SPACE|SKIP SQUARE", "BACKSP|TAKE BACK", "ENTER|PLAY", "ESC|CLEAR", "NO ARROW: TYPE", "8D WORD|ACROSS", "D8 WORD|DOWN", "ex ABC|EXCHANGE", "pass|PASS", 0},
 {"CTRL J|MIX RACK", "CTRL K|SORT RACK", "CTRL <>|MOVE TILE", "F2|EXCHANGE", "CTRL M|SIMULATE", "CTRL E|ENDGAME", "CTRL B F|TURNS", "CTRL P|PAUSE", "CTRL N|NEW GAME", "CTRL S|SAVE", "CTRL ,|OPTIONS", "CTRL Q|QUIT", "F10|MENU", "MOUSE: CLICK OR DRAG", 0},
 {"MAGPIE VS MAGPIE", "SPACE|PAUSE, GO ON", "ENTER|ONE PLAY", "F10|MENU, PACE", "THE REVIEW", "ENTER|SEE, GRADE", "< >|TURN", "UP DOWN|PLAY", "CTRL M|SIMULATE", "TAB|OTHER MAGPIE", "ESC|BACK", 0}};
static void keys(void) { u8 i, r = 0; const char *const *k = keyhelp[page]; static const char *const of[3] = {"KEYS, 1 OF 3", "KEYS, 2 OF 3", "KEYS, 3 OF 3"}; g_put(0, 0, of[page], T_AMBER); g_rule(0); for (i = 0, r = 1; k[i] && r < gr - 3; i++, r++) { char b[24]; u8 n = 0; const char *s = k[i]; while (*s && *s != '|') b[n++] = *s++; b[n] = 0; g_put(r, 0, b, *s ? T_AMBER : T_MUTED); if (*s) g_put(r, 9, s + 1, T_TEXT); } }
static void pick(void) { u8 i, r = 2, c = 0; char b[2]; b[1] = 0; g_put(r, 0, "THE BLANK IS", T_AMBER); g_rule(r); r += 2; for (i = 1; i < 27; i++) { b[0] = '@' + i; g_put(r, c, b, T_TEXT); g_hot(r, c ? c - 1 : 0, c + 1, EV_LETTER + i); c += 3; if (c >= 21) { c = 0; r++; } } }
static void pct(char *b, s16 w) { if (w) *b++ = '-'; tenths(b, w); while (*b) b++; *b++ = '%'; *b = 0; }
/* what turn i gave up: winning chances, or points if they are what it is graded by */
static void loss(char *b, u8 i) { const Judge *j = &G.j[i]; if ((j->how & J_DECIDED) || (j->how == J_SOLVED && !j->w)) eqs(b, -j->p); else pct(b, j->w); }
/* the rule over the summary is a bar while the turns are simulated: how much of this round is done, of all the turns that are reviewed */
void ui_part(void) { extern volatile u16 goal; u16 a = 0, b = 0, n; u8 i; if (phase != 2 || !judging) { g_part(1, 0); return; } for (i = 0; i < G.n; i++) if (ours(i) && G.t[i].rank && G.j[i].how != J_SOLVED) { n = i + 1 == judging && sim.turn == i ? sim.n : G.j[i].n; b++; a += n >= goal ? 256 : (u16)(((u32)n << 8) / goal); } g_part(1, b ? (u8)((u32)a * 255 / ((u32)b << 8)) : 0); }
/* line i of the mistakes, 0 the whole game: the lines it needs; drawn at r, if that is not 0 */
static u8 mistake(u8 i, u8 rw, u8 r) { char b[40], s[12], t[4]; u8 k, g, h, n; if (!i) { if (r) g_put(r, 0, "WHOLE GAME", T_TEXT); return 1; } k = sum.worst[i - 1]; num(t, k + 1); loss(s, k); n = play_text(b, &G.t[k].p, 1); h = tall(t, rw, b, n, s); if (r) { g = gcol[grade(k)]; g_prow(r, t, rw, b, s, g, g, h); } return h; }
static void summary(void) { u8 i, k, r = 2, n, rw, h; char b[40]; if (!phase) { history(); return; }
  if (phase == 1) { g_put(r, 0, "REVIEWING", T_AMBER); r++; g_bar(r, done, todo ? todo : 1); r++; } g_rule(r - 1); ui_part();
  for (i = 0; i < 5; i++, r++) { num(b, sum.count[i]); g_put(r, 0, gradename[i], gcol[i]); g_right(r, b, gcol[i]); } tenths(b, sum.w); g_put(r, 0, "WIN% LOST", T_TEXT); g_right(r, b, T_TEXT); r++; eqs(b, sum.lost); g_put(r, 0, "POINTS LOST", T_TEXT); g_right(r, b, T_TEXT); g_rule(r); r++; if (phase == 1) return;
  if (r + sum.nworst + 1 < BOT + 1) g_put(r++, 0, WATCHED ? whom ? "MISTAKES OF MAGPIE 2" : "MISTAKES OF MAGPIE 1" : "BIGGEST MISTAKES", T_MUTED); n = BOT + 1 - r;
  for (rw = 1, i = 0; i < sum.nworst; i++) if (sum.worst[i] > 8) rw = 2;
  /* from which on: as many as there is room for, the chosen one among them */
  if (msel < sumtop) sumtop = msel; if (sumtop > sum.nworst) sumtop = sum.nworst; for (h = 0, i = msel + 1; i > sumtop; i--) if ((h += mistake(i - 1, rw, 0)) > n) { sumtop = i; break; }
  for (h = 0, i = sum.nworst + 1; i; i--) if ((h += mistake(i - 1, rw, 0)) > n) break; if (sumtop > i) sumtop = i;
  for (i = sumtop; i <= sum.nworst; i++) { h = mistake(i, rw, 0); if (r + h > BOT + 1) break; mistake(i, rw, r); for (k = 0; k < h; k++, r++) { g_line(r, i == msel ? B_SEL : B_PANEL, i == msel ? T_BLUE : 0); g_hot(r, 0, gc - 1, EV_ITEM + i); } } }
/* a play's place in the simulation */
static u8 armof(const Play *p) { u8 k; for (k = 0; k + 1 < sim.arms && !same_play(p, &arm[k]); k++) ; return k; }
/* a play and its numbers, in one line if they fit, else in two. Returns the lines it took; draw 0: only that */
static u8 figures(const Play *p, char *b) { char *e; u8 k, amber = 0, n = 0; *b = 0; if (sim.n && sim.arms && sim.turn == at) { k = armof(p); if (sim.cnt[k]) { tenths(b, (s16)((sim.win[k] << 2) / sim.cnt[k])); while (*b) b++; *b++ = '\t'; eqs(b, (s16)(sim.eq[k] / (s16)sim.cnt[k])); amber = k == sim_best(); } } else { num(b, p->score); while (*b) b++; *b++ = '\t'; *b = 0; if (G.t[at].rank) eqs(b, p->eq); } for (e = b; *e; e++) n++; if (n > play_eqw) play_eqw = n; return amber; }
/* the list's order: by the simulation's winning chances as they stand, ties by equity; without one as the engine put them */
u8 ord[NBEST];
void order(void) { const Best *b = best_of(at); u16 key[NBEST], w; s16 eq[NBEST], e; u8 i, j, k, table = sim.n && sim.arms && sim.turn == at;
  for (i = 0; i < b->n; i++) { w = 0; e = 0; if (table) { k = armof(&b->p[i]); if (sim.cnt[k]) { w = (u16)(sim.win[k] * 40 / sim.cnt[k]) + 1; e = (s16)(sim.eq[k] / (s32)sim.cnt[k]); } }
    for (j = i; j && (w > key[j - 1] || (w == key[j - 1] && w && e > eq[j - 1])); j--) { key[j] = key[j - 1]; eq[j] = eq[j - 1]; ord[j] = ord[j - 1]; } key[j] = w; eq[j] = e; ord[j] = i + 1; } }
/* under the columns WIN% and EQ, how far the play made is from the first of the list, by the figures shown; without a simulation, or with the endgame solved, what the review found. The grade's word goes
   by the review's own figure, which trusts a short simulation less. A gain is no fault, and not in its color */
static u8 gaps(char *b, u8 *cw, u8 *ce, u8 table) { const Judge *j = &G.j[at]; const Best *l = best_of(at); s16 w = -j->w, e = -j->p; u8 m = sim.judged, k, n = 0, t = table && j->how != J_SOLVED && l->n && m < sim.arms && sim.cnt[m]; char *z;
  if (t && sim.cnt[k = armof(&l->p[ord[0] - 1])]) { w = (s16)((sim.win[m] << 2) / sim.cnt[m]) - (s16)((sim.win[k] << 2) / sim.cnt[k]); e = (s16)(sim.eq[m] / (s32)sim.cnt[m]) - (s16)(sim.eq[k] / (s32)sim.cnt[k]); }
  if (w > 0) *b++ = '+'; tenths(b, w); while (*b) b++; if (!table) *b++ = '%'; *b++ = '\t'; z = b; if (e > 0) *b++ = '+'; eqs(b, e); while (z[n]) n++; *cw = w < 0; *ce = e < 0; return n; }
static u8 entry(u8 r, u8 i, u8 end, u8 draw) { const Turn *t = &G.t[at]; const Play *p = i ? &best_of(at)->p[i - 1] : &t->p; char s[40], f[20]; u8 h, k, amber = figures(p, f);
  play_text(s, p, 1); h = g_play(0, "", 0, s, f, 0, 0, 0, 0); if (!draw) return h; if (r + h > end) return 0;
  for (k = 0; k < h; k++) { g_line(r + k, i == best ? B_SEL : B_PANEL, i == best ? T_BLUE : 0); g_hot(r + k, 0, gc - 1, EV_ITEM + i); } return g_prow(r, "", 0, s, f, i && same_play(p, &t->p) ? T_GOOD : T_TEXT, amber ? T_AMBER : T_MUTED, h); }
static void moves(void) { const Turn *t = &G.t[at]; Best *b = best_of(at); u8 i, r = 2, n, h, end = BOT + 1, simmed = sim.n && sim.arms && sim.turn == at, first_ = 1, need, g = t->rank ? grade(at) : 0, cw = 0, ce = 0; char s[16], f[20], v[24]; if (at >= G.n) return; if (t->rank) order();
  g_line(r, B_PANEL, mover(at) == you ? T_P1 : T_P2); n = g_put(r, 0, "TURN ", T_AMBER); num(s, at + 1); n = g_put(r, n, s, T_AMBER); n = g_put(r, n, "/", T_AMBER); num(s, G.n); g_put(r, n, s, T_AMBER); if (simmed) { num(s, sim.n); g_put(r, gc - 6 - slen(s), s, T_AMBER); g_right(r, sim.n == 1 ? "ITER" : "ITERS", T_AMBER); } g_rule(r); if (simming) { u16 z = 25; while (z <= sim.n && z < 12800) z += z; g_part(r, (u8)((u32)sim.n * 255 / z)); } r++;       /* how far to the next mark: 25, 50, 100 .. */
  play_eqw = 5; for (i = 0; i <= (t->rank ? b->n : 0); i++) figures(i ? &b->p[i - 1] : &t->p, f); if (g && (n = gaps(v, &cw, &ce, simmed)) > play_eqw) play_eqw = n; g_prow(r, "", 0, "PLAY", simmed ? "WIN%\tEQ" : t->rank ? "PTS\tEQ" : "PTS\t", T_MUTED, T_MUTED, 1); g_rule(r); r++; r += entry(r, 0, end, 1); if (!t->rank) { g_rule(r - 1); return; } if (g) { g_prow(r, gradename[g], slen(gradename[g]), "", v, gcol[g], cw ? gcol[g] : T_TEXT, 1); g_eqcolor(r, ce ? gcol[g] : T_TEXT); } else g_put(r, 0, gradename[0], gcol[0]); g_rule(r); r++;
  /* from which play on, so that the one looked at is seen */
  if (best) { need = 0; for (first_ = 1; first_ < b->n && ord[first_ - 1] != best; first_++) ; for (; first_; first_--) { need += entry(0, ord[first_ - 1], 0, 0); if (r + need > end) { first_++; break; } if (first_ == 1) break; } if (!first_) first_ = 1; }
  for (i = first_; i <= b->n && r < end; i++) { h = entry(r, ord[i - 1], end, 1); if (!h) break; r += h; } }
/* ---- the lower lines ---- */
void ui_msg(void) { const char *s = msg; u8 r, k; static const u8 mc[4] = {T_TEXT, T_GOOD, T_BAD, T_MUTED}; g_clear(BOT + 1, BOT + 3, B_PANEL); for (r = 0; r < 2 && *s; r++) { char b[GCOLS + 2]; u8 n = 0, sp = 0; while (s[n] && n < gc) { if (s[n] == ' ') sp = n; n++; } if (s[n] && s[n] != ' ' && sp) n = sp; for (k = 0; k < n; k++) b[k] = s[k]; b[k] = 0; g_put(BOT + 1 + r, 0, b, mc[msgcol]); s += n; while (*s == ' ') s++; } if (*s) grid_cut++; }
static void boxline(void) { char b[48], s[8]; u8 r = BOT, n; if (side != P_HIST || G.over || G.turn != you || focus == F_NONE) return; g_line(r, B_SEL, T_BLUE);
  if (focus == F_SWAP) { u8 i; n = 3; b[0] = 'e'; b[1] = 'x'; b[2] = ' '; for (i = 0; i < 7; i++) if (slotused[i]) b[n++] = slot[i] ? '@' + slot[i] : '?'; b[n] = 0; g_put(r, 0, b, T_TEXT); return; }
  if (boxn) { u8 k = boxn > gc - 6 ? boxn - (gc - 6) : 0; for (n = 0; box[k + n]; n++) b[n] = box[k + n]; b[n] = 0; g_caret(r, g_put(r, 0, b, T_TEXT)); } else if (npend) { if (pvok) { num(s, pv.score); play_text(b, &pv, 1); g_prow(r, "", 0, b, s, T_TEXT, T_TEXT, 1); } else g_put(r, 0, "...", T_TEXT); } else g_put(r, 0, arrow ? "TYPE THE WORD" : "8D WORD, ex AB, pass", T_MUTED); if (boxn && npend && pvok) { num(s, pv.score); g_right(r, s, T_TEXT); } }
typedef struct { const char *key, *what; u16 code; } Hint; static u8 hn, left_; static void hint(const char *k, const char *w, u16 code) { u8 r = gr - 3 + hn / 2, c = hn & 1 ? gc / 2 : 0, n = g_put(r, c, k, T_AMBER); n = g_put(r, n + 1, w, T_MUTED); if (n > gc || (hn & 1 && left_ > gc / 2 - 1)) grid_cut++; left_ = n; g_hot(r, c, n - 1, code); hn++; }
static void hints(void) { hn = 0;
  if (prog) { if (probad) hint("ESC", "LEAVE", 27); return; }
  if (side == P_KEYS) { hint("ENTER", page == 2 ? "BACK" : "MORE", 13); hint("ESC", "BACK", 27); return; }
  if (side == P_PAUSE) { hint("ENTER", "GO ON", 13); return; }
  if (side == P_PICK) { hint("ESC", "CANCEL", 27); return; }
  if (side == P_TITLE || side == P_MENU) { hint("ENTER", "OK", 13); if (side == P_MENU || inopt) hint("ESC", "BACK", 27); else hint("CTRL Q", "QUIT", 'Q' | MC); hint("F1", "KEYS", K68_F1); return; }
  if (side == P_UNSEEN) { hint("ESC", "BACK", 27); return; }
  if (side == P_MOVES) { u8 k = at < G.n && G.t[at].rank; /* CTRL E SOLVE is as wide as half of the narrower panel: it stands at the right */
    hint("LEFT", "TURN", K68_LEFT); if (at >= G.n) hn++; else if (!k) hint("ENTER", "GRADE", 13); else if (simming) hint("CTRL M", "STOP", 'M' | MC); else if (G.t[at].bag) hint("CTRL M", "SIM", 'M' | MC); else hint("CTRL E", "SOLVE", 'E' | MC);
    hint("RIGHT", "TURN", K68_RIGHT); if (k) hint("UP DOWN", "PLAY", K68_DOWN); else hn++; hint("ESC", "BACK", 27); hint("F1", "KEYS", K68_F1); return; }
  if (side == P_SUM) { if (phase == 1) { hint("ESC", "STOP", 27); return; } hint("ENTER", phase ? "SEE" : "GO ON", 13); hint("CTRL N", "NEW", 'N' | MC); hint("CTRL S", "SAVE", 'S' | MC); if (WATCHED && phase) hint("TAB", whom ? "MAGPIE 1" : "MAGPIE 2", 9); hint("F10", "MENU", K68_F1 + 9); return; }
  if (WATCHED && !G.over) { hint("SPACE", pace == 2 ? "STEP" : halt ? "GO ON" : "PAUSE", ' '); if (pace == 2) hn++; else hint("ENTER", "STEP", 13); hint("F10", "MENU", K68_F1 + 9); hint("F1", "KEYS", K68_F1); return; }
  if (focus == F_NONE) { if (msgcol == 3) hint("ESC", "PLAY NOW", 27); return; }
  if (focus == F_SWAP) { hint("ENTER", "DONE", 13); hint("ESC", "CANCEL", 27); return; }
  if (npend || boxn) { hint("ENTER", "PLAY", 13); hint("ESC", "CLEAR", 27); if (arrow) { hint("SPACE", "SKIP", ' '); hint("TAB", "TURN", 9); } else { hint("BACKSP", "BACK", 8); hint("CTRL J", "MIX", 'J' | MC); } }
  else if (arrow) { hint("TAB", "TURN", 9); hint("ESC", "NO ARROW", 27); hint("SPACE", "SKIP", ' '); hint("F2", "EXCHANGE", K68_F1 + 1); }
  else { hint("TAB", "ARROW", 9); hint("F2", "EXCHANGE", K68_F1 + 1); hint("CTRL J", "MIX", 'J' | MC); hint("CTRL K", "SORT", 'K' | MC); }
  hint("F10", "MENU", K68_F1 + 9); hint("F1", "KEYS", K68_F1); }
static void panel(void) { g_clear(0, gr, B_PANEL); g_clear(gr - 3, gr, B_BG);
  if (side == P_KEYS) keys(); else { if (side == P_TITLE) title(); else { scores(); g_rule(1); if (side == P_HIST) history(); else if (side == P_MENU) menu(2); else if (side == P_UNSEEN) tracking(); else if (side == P_SUM) summary(); else if (side == P_MOVES) moves(); else if (side == P_PICK) pick(); else g_put(3, 0, "PAUSED", T_AMBER); } if (side != P_KEYS) { ui_msg(); boxline(); } } hints(); }
void ui(u8 parts) { if (parts & U_BOARD) board(); if (parts & U_RACK) rack(); if (parts & U_BOARD && parts & U_RACK) fresh = 0; if (parts & U_PANEL) { panel(); grid_show(); } }
void ui_clocks(void) { if (side != P_KEYS && clocked()) { scores(); g_rule(1); grid_show(); } }
void ui_full(void) { d_begin((lace ? L_PALACE : L_PAL) + (m_hz == 60), light); grid_layout(); fresh = 1; pix_fill(0, 0, scr.w, scr.h, &inks[0]); pix_fill(lay->panx, 0, lay->panw, scr.h, &inks[16 + T_PANEL]); d_coords(); ui(U_PANEL); ui(U_ALL); }
