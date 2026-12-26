#include "app.h"
#include "sim.h"
#include "platform.h"           /* its limits: SLOW, LOWTIME, BAGPLAYS, BAGTIME */
#ifndef KNOWN
#define KNOWN(i) 0              /* keep.c: the turn's analysis was saved */
#endif
#ifdef CONSOLE_SNES
#define KEEPSYM __attribute__((used))   /* the robot looks these up */
#else
#define KEEPSYM
#endif
#if defined CONSOLE_GB || defined CONSOLE_SNES || defined NARROW
#define T(wide, narrow) narrow
#else
#define T(wide, narrow) wide
#endif
KEEPSYM u8 nolabels, light, nopoints, vowels, clk, hz = 60, kind, cur = 0x77, down, focus, slot[7], slotused[7], sel, side, phase, mn, msel, you, level, first, at, best, done, todo; const char *mitem[10], *mtitle; const Play *hl; Play shownplay; Summary sum;
char line[32]; u8 ln; u16 tick;
#if defined CONSOLE_SNES || defined CONSOLE_GB || defined NARROW
#define INACCNAME "INACC"
#else
#define INACCNAME "INACCURACY"
#endif
const char *const gradename[5] = {"BEST", "GOOD", INACCNAME, "MISTAKE", "BLUNDER"}; const char *const gradesign[5] = {"*", " ", "?!", "?", "??"};
KEEPSYM u8 np; static u8 psq[7], ptile[7], pslot[7]; Play pv; static u8 pvr;
static const char *const levels[5] = {"FULL POWER", "RATED 2200", "RATED 1800", "RATED 1400", "RATED 1000"}; static const char *const firsts[3] = {T("DRAW FOR FIRST", "DRAW TILES"), "YOU START", T("MAGPIE STARTS", "IT STARTS")};

static const char *const lnames[2] = {T("LABELS ON", "LABELS ON"), T("LABELS OFF", "LABELS OFF")}; static const char *const tnames[2] = {T("COLORS DARK", "DARK"), T("COLORS LIGHT", "LIGHT")}; static const char *const pnames[2] = {"POINTS ON", "POINTS OFF"}; static const char *const onames[2] = {"RACK A-Z", T("VOWELS FIRST", "VOWELS 1ST")};

/* ---- text ---- */
void s_start(void) { ln = 0; line[0] = 0; }
void s_ch(char c) { if (ln < 31) line[ln++] = c; line[ln] = 0; }
void s_str(const char *s) { while (*s) s_ch(*s++); }
void s_to(u8 col) { while (ln < col) s_ch(' '); }
void s_num(s16 v, u8 w) { static char b[7]; u8 n = 0, neg = 0, d; if (v < 0) { neg = 1; v = -v; } do { d = 0; if (v < 10) { d = (u8)v; v = 0; } else { s16 q = v / 10; d = (u8)(v - ((q << 3) + (q << 1))); v = q; } b[n++] = '0' + d; } while (v); if (neg) b[n++] = '-'; while (w > n) { s_ch(' '); w--; } while (n) s_ch(b[--n]); }
void s_eq(s16 e, u8 w) { static const char t[8] = {'0','1','3','4','5','6','8','9'}; s16 a = e < 0 ? -e : e; u8 m = ln; if (e < 0) s_ch('-'); s_num(a >> 3, 0); s_ch('.'); s_ch(t[a & 7]); m = ln - m; if (m < w) { u8 k = w - m, i; if (ln + k > 31) return; for (i = ln + 1; i--; ) { line[i + k] = line[i]; if (i == (u8)(ln - m)) break; } for (i = 0; i < k; i++) line[ln - m + i] = ' '; ln += k; } }
u8 hidden;      /* an exchange to be written as its number of tiles: ex 3 */
/* a play as MAGPIE writes it: 8D TR(AY)NEs. The letters already on the board are read from the board */
void s_play(const Play *p, u8 max) { u8 i, q, t, r = p->sq >> 4, c = p->sq & 15, in = 0, e = ln + max;
  if (p->dir == PASS) { s_str("PASS"); return; }
  if (p->dir == EXCHANGE) { s_str("ex "); if (hidden) { s_num(p->n, 0); return; } for (i = 0; i < p->n; i++) s_ch(p->t[i] ? '@' + p->t[i] : '?'); if (ln > e) { ln = e; line[ln] = 0; } return; }
  if (p->dir == DOWN) s_ch('A' + c); s_ch(r >= 9 ? '[' + (r - 9) : '1' + r); if (p->dir == ACROSS) s_ch('A' + c); s_ch(' ');
  q = p->sq; for (i = 0; i < p->len; i++) { t = p->t[i]; if (!t) { if (!in) { s_ch('('); in = 1; } t = let[0][q]; } else if (in) { s_ch(')'); in = 0; } s_ch((t & BLANK ? '`' : '@') + (t & 31)); q += p->dir ? 16 : 1; } if (in) s_ch(')');
  if (ln > e) { ln = e; line[ln - 1] = '.'; line[ln] = 0; } }

/* just the word */
void s_word(const Play *p, u8 max) { u8 i, q = p->sq, t; if (p->dir > DOWN) { s_play(p, max); return; } for (i = 0; i < p->len; i++) { t = p->t[i]; if (!t) t = let[0][q]; if (i < max) s_ch((t & BLANK ? '`' : '@') + (t & 31)); q += p->dir ? 16 : 1; } }

/* ---- what the board shows ---- */
static u8 inplay(const Play *p, u8 i) { u8 k; if (p->dir > DOWN) return 0; if (p->dir) { if ((i ^ p->sq) & 15) return 0; if (i < p->sq) return 0; k = (u8)(i - p->sq) >> 4; } else { if ((i ^ p->sq) & 0xF0) return 0; if (i < p->sq) return 0; k = i - p->sq; } return k < p->len ? p->t[k] : 0; }
u8 look(u8 i) FAR { u8 t = let[0][i], k; if (hl && (k = inplay(hl, i)) != 0) { kind = Q_LAST; return k; } if (t) { kind = Q_TILE; return t; } for (k = 0; k < np; k++) if (psq[k] == i) { kind = Q_PEND; return ptile[k]; } kind = Q_EMPTY; return 0; }
static void playsq(const Play *p) { u8 i, q; if (!p || p->dir > DOWN) return; q = p->sq; for (i = 0; i < p->len; i++) { if (p->t[i]) v_sq(q); q += p->dir ? 16 : 1; } }
static void highlight(const Play *p) { const Play *o = hl; static Play old; if (o) { old = *o; } hl = p; if (o) playsq(&old); playsq(p); }

u8 unseen(u8 *c) { static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; u8 i, n = 0, t; for (i = 0; i < 27; i++) c[i] = dist[i] - G.rack[you][i]; for (i = 0; i < 240; i++) if ((t = let[0][i]) != 0) c[t & BLANK ? 0 : t]--; for (i = 0; i < 27; i++) n += c[i]; return n; }

/* ---- pad: what was just pressed, arrows repeat ---- */
static u8 held; static u8 rep;
static u8 key(void) { u8 k = v_pad(), n = k & (u8)~held; tick++; if ((k & 15) && (k & 15) == (held & 15)) { if (++rep >= 16) { rep = 12; n |= k & 15; } } else rep = 0; held = k; return n; }
/* ---- the clocks: whoever is to move pays for the time ---- */
static u16 before; static u8 running; static const u8 minutes[4] = {0, 5, 10, 25}; static const char *const cnames[4] = {"UNTIMED", "5 MINUTES", "10 MINUTES", "25 MINUTES"};
static void clock_run(void) { u16 n = v_ticks(), d = n - before; u8 p = G.turn, c = 0; before = n; if (!running) return; d += G.frac[p]; while (d >= hz) { d -= hz; G.left[p]--; c = 1; } G.frac[p] = (u8)d; if (c) v_clocks(); }
void think_tick(void) FAR { if (cutkeys && (v_held() & cutkeys)) simcut = 1; if (running) { s16 s = G.left[G.turn]; clock_run(); if (s != G.left[G.turn]) v_pad(); } }
/* ten points for each minute over, or part of one */
static void overtime(void) { u8 p; s16 l, pen; for (p = 0; p < 2; p++) { l = G.left[p]; pen = 0; while (l < 0) { l += 60; pen += 10; } G.score[p] -= pen; G.last[p] -= pen; } }
static u8 waitkey(void) { u8 k; v_hint(); do { k = key(); clock_run(); } while (!k); return k; }
static void show(u8 p) { side = p; v_side(); }
static u8 menu(const char *title, u8 n, u8 start) { u8 k, was = side; mtitle = title; mn = n; msel = start; if (was == P_TITLE) v_side(); else show(P_MENU);
  for (;;) { k = waitkey(); if (k & K_U) { msel = msel ? msel - 1 : n - 1; v_side(); } if (k & K_D) { msel = msel + 1 < n ? msel + 1 : 0; v_side(); } if (k & (K_A | K_S)) { if (was != P_TITLE) show(was); return msel; } if (k & K_B) { if (was != P_TITLE) show(was); return 255; } } }

/* ---- the person's turn ---- */
/* the rack in order: letters, blanks, gaps, or vowels before the rest. Tiles laid on the board stay laid */
static u8 place_of(u8 t) { if (t == 255) return 99; if (!t) return 98; return vowels && !(t == 1 || t == 5 || t == 9 || t == 15 || t == 21) ? t + 32 : t; }
static void swap_slots(u8 i, u8 j) { u8 t, k; t = slot[i]; slot[i] = slot[j]; slot[j] = t; t = slotused[i]; slotused[i] = slotused[j]; slotused[j] = t; for (k = 0; k < np; k++) if (pslot[k] == i) pslot[k] = j; else if (pslot[k] == j) pslot[k] = i; if (sel == i) sel = j; else if (sel == j) sel = i; }
static void arrange(void) { u8 i, j; for (i = 1; i < 7; i++) for (j = i; j && place_of(slot[j - 1]) > place_of(slot[j]); j--) swap_slots(j, j - 1); }
static u8 sure(const char *t);
static void rack_show(const u8 *r) { u8 i, j, n = 0; for (i = 1; i < 28; i++) { u8 t = i == 27 ? 0 : i; for (j = 0; j < r[t]; j++) slot[n++] = t; } while (n < 7) slot[n++] = 255; for (i = 0; i < 7; i++) slotused[i] = 0; arrange(); sel = 0; v_rack(); }
static void moveto(u8 i) { u8 o = cur; cur = i; v_sq(o); v_sq(i); }
static u8 filled(u8 i) { u8 k; if (let[0][i]) return 1; for (k = 0; k < np; k++) if (psq[k] == i) return 1; return 0; }
static u8 beyond(u8 i) { return (i & 15) == 15 || i >= 240; }
static void preview(void) { pvr = E_LINE; if (np) { pvr = check_play(psq, ptile, np, &pv); }
  if (!np) v_msg(focus == F_RACK ? "PICK A TILE" : "", 3);
  else if (pvr == E_LINE) v_msg("NOT IN ONE LINE", 3); else if (pvr == E_GAP) v_msg("THERE IS A GAP", 3); else if (pvr == E_TOUCH) v_msg(onboard ? "MUST TOUCH A TILE" : "MUST COVER THE CENTRE", 3);
  else { s_start(); s_play(&pv, 18); s_str("  "); s_num(pv.score, 0); v_msg(line, 0); } }
static void nextsel(void) { u8 i; for (i = 0; i < 7; i++) { if (slot[sel] != 255 && !slotused[sel]) return; sel = sel == 6 ? 0 : sel + 1; } }
volatile u8 asking;       /* the letter shown while a blank's is asked for */
static u8 pickletter(void) { u8 c = 5, k; for (;;) { asking = c; s_start(); s_str("BLANK IS: "); s_ch('@' + c); v_msg(line, 1); k = waitkey(); if (k & (K_U | K_R)) c = c == 26 ? 1 : c + 1; if (k & (K_D | K_L)) c = c == 1 ? 26 : c - 1; if (k & (K_A | K_S)) { asking = 0; return c; } if (k & K_B) { asking = 0; return 0; } } }
static void lay_tile(void) { u8 t, i; if (np == 7 || filled(cur) || slot[sel] == 255 || slotused[sel]) return; t = slot[sel]; if (!t) { t = pickletter(); if (!t) { preview(); return; } t |= BLANK; }
  psq[np] = cur; ptile[np] = t; pslot[np++] = sel; slotused[sel] = 1; i = cur; do i += down ? 16 : 1; while (!beyond(i) && filled(i)); if (beyond(i)) v_sq(cur); else moveto(i); nextsel(); v_rack(); preview(); }
static void take_last(void) { if (!np) return; np--; slotused[pslot[np]] = 0; sel = pslot[np]; moveto(psq[np]); v_rack(); preview(); }
static void take_all(void) { u8 i, n = np; np = 0; for (i = 0; i < n; i++) { slotused[pslot[i]] = 0; v_sq(psq[i]); } v_rack(); }
static void take_at(u8 i) { u8 k; for (k = 0; k < np; k++) if (psq[k] == i) { slotused[pslot[k]] = 0; sel = pslot[k]; np--; for (; k < np; k++) { psq[k] = psq[k + 1]; ptile[k] = ptile[k + 1]; pslot[k] = pslot[k + 1]; } v_sq(i); v_rack(); preview(); return; } }
static void shuffle(void) { u8 i, j; for (i = 6; i; i--) { j = (u8)(tick * 7 + i * 3) % (i + 1); if (i != j) swap_slots(i, j); } nextsel(); v_rack(); }
static u8 try_play(void) { u8 i; if (!np) return 0; pvr = check_play(psq, ptile, np, &pv); if (pvr == OK) return 1; if (pvr != E_WORD) { preview(); return 0; }
  s_start(); for (i = 0; i < 16 && badword[i]; i++) s_ch('@' + badword[i]); s_str(" IS NOT A WORD"); v_msg(line, 2); return 0; }
static u8 swap_tiles(void) { u8 k, i, n; take_all(); focus = F_SWAP; sel = 0; v_sq(cur); v_rack(); v_msg(T("MARK TILES TO EXCHANGE, THEN START", "MARK TILES, THEN START"), 1);
  for (;;) { k = waitkey(); if (k & K_L) sel = sel ? sel - 1 : 6; if (k & K_R) sel = sel == 6 ? 0 : sel + 1; if ((k & K_A) && slot[sel] != 255) slotused[sel] ^= 1; if (k & (K_L | K_R | K_A)) v_rack();
    if (k & K_B) { for (i = 0; i < 7; i++) slotused[i] = 0; focus = F_BOARD; v_rack(); v_sq(cur); preview(); return 0; }
    if (k & (K_S | K_C)) { n = 0; for (i = 0; i < 16; i++) pv.t[i] = 0; for (i = 0; i < 7; i++) if (slotused[i]) pv.t[n++] = slot[i]; if (!n) { if (!sure("PASS?")) { v_rack(); continue; } pv.dir = PASS; pv.sq = pv.len = pv.n = 0; pv.score = pv.eq = 0; return 1; } pv.dir = EXCHANGE; pv.sq = 0; pv.score = 0; pv.len = pv.n = n; pv.eq = leave_after(&pv); return 1; } } }
static void set_labels(void) { nolabels ^= 1; v_board(); v_keep(); }
static void set_light(void) { light ^= 1; v_theme(); v_keep(); }
u8 plies = 2; static const char *const plnames[4] = {T("SIM 1 PLY", "SIM 1 PLY"), T("SIM 2 PLIES", "SIM 2 PLY"), T("SIM 3 PLIES", "SIM 3 PLY"), T("SIM 4 PLIES", "SIM 4 PLY")};
static void options(void) { u8 k = 0; inopt = 1; for (;;) { mitem[0] = lnames[nolabels]; mitem[1] = tnames[light]; mitem[2] = pnames[nopoints]; mitem[3] = onames[vowels]; mitem[4] = plnames[plies - 1]; mitem[5] = "BACK"; k = menu("OPTIONS", 6, k); if (k == 0) set_labels(); else if (k == 1) set_light(); else if (k == 2) { nopoints ^= 1; v_board(); v_rack(); v_keep(); } else if (k == 3) { vowels ^= 1; arrange(); v_rack(); v_keep(); } else if (k == 4) { plies = plies == 4 ? 1 : plies + 1; v_keep(); } else break; } inopt = 0;  }
static u8 sure(const char *t) { mitem[0] = "NO"; mitem[1] = "YES"; return menu(t, 2, 0) == 1; }
/* returns 1 with the play in pv, 2 when the game is given up */
static u8 person(void) { u8 k, i, m; np = 0; focus = F_BOARD; rack_show(G.rack[you]); nextsel(); v_rack(); v_sq(cur); s_start(); s_str("YOUR TURN"); v_msg(line, 1);
  for (;;) { k = waitkey();
    if (k & K_S) { if (focus == F_BAG) focus = F_BOARD; m = 0; if (np) mitem[m++] = "PLAY"; i = m; mitem[m++] = "EXCHANGE"; mitem[m++] = "PASS"; mitem[m++] = T("UNSEEN TILES", "UNSEEN"); mitem[m++] = "SHUFFLE"; mitem[m++] = "TAKE BACK"; mitem[m++] = "OPTIONS"; mitem[m++] = T("END THE GAME", "END GAME"); m = menu("YOUR TURN", m, 0); if (m == 255) continue; if (i && !m) { if (try_play()) return 1; continue; } m -= i;
      if (m == 0) { if (G.nbag < 7) { v_msg("TOO FEW TILES IN THE BAG", 2); continue; } if (swap_tiles()) return 1; }
      else if (m == 1) { if (!sure("PASS?")) continue; take_all(); for (i = 0; i < 16; i++) pv.t[i] = 0; pv.dir = PASS; pv.sq = pv.len = pv.n = 0; pv.score = 0; pv.eq = 0; return 1; }
      else if (m == 2) { show(P_UNSEEN); waitkey(); show(P_HIST); } else if (m == 3) shuffle(); else if (m == 4) { take_all(); preview(); } else if (m == 5) options(); else if (sure(T("END THE GAME?", "END GAME?"))) { take_all(); return 2; }
      continue; }
    if ((k & K_C) && focus != F_BAG) { if (focus == F_RACK) shuffle(); else { down ^= 1; v_sq(cur); } continue; }
    if (focus == F_BAG) { if (k & K_A) { show(P_UNSEEN); waitkey(); show(P_HIST); } if (k & (K_L | K_B | K_D | K_U)) { focus = F_BOARD; v_side(); v_sq(cur); preview(); } continue; }
    if (focus == F_BOARD) { i = cur; if (k & K_U) i -= i >= 16 ? 16 : 0; if (k & K_D) { if (i < 224) i += 16; else { focus = F_RACK; nextsel(); v_sq(cur); v_rack(); preview(); continue; } } if ((k & K_L) && (i & 15)) i--; if (k & K_R) { if ((i & 15) < 14) i++; else { focus = F_BAG; v_sq(cur); v_side(); v_msg("", 3); continue; } } if (i != cur) moveto(i);
      if (k & K_A) { if (let[0][cur]) continue; if (filled(cur)) take_at(cur); focus = F_RACK; nextsel(); v_sq(cur); v_rack(); preview(); } if (k & K_B) take_last(); }
    else { if (k & K_L) { do sel = sel ? sel - 1 : 6; while (slotused[sel] && np < 7); v_rack(); } if (k & K_R) { do sel = sel == 6 ? 0 : sel + 1; while (slotused[sel] && np < 7); v_rack(); }
      if (k & K_A) { if (filled(cur)) { focus = F_BOARD; v_rack(); v_sq(cur); } else lay_tile(); }
      if (k & K_D) { down ^= 1; v_sq(cur); } if (k & K_U) { focus = F_BOARD; v_rack(); v_sq(cur); } if (k & K_B) { if (np) take_last(); else { focus = F_BOARD; v_rack(); v_sq(cur); } } } } }

/* ---- the computer's turn ---- */
#ifndef SLOW
#define SLOW 0
#endif
#ifndef LOWTIME
#define LOWTIME 15
#endif
volatile u8 blanktry;  /* letters a blank was tried as on the last turn, 0 for all: fewer as the clock runs down */
static u8 blank_letters(void) { s16 l = G.left[G.turn]; u8 low = LOWTIME; if (!running || (!rk[0] && (inbag || !orack[0]))) return 0; if (rk[0] > 1) low += low >> 1; if (l < low) return 1; l -= low; if (l < low) return 4; l -= low; return l < low ? 8 : 0; }
#ifndef ENDPLAY         /* searches for an endgame in play, a minute at most, over its best 16 plays; the review has ENDBUDGET. tools/deep.py: what more of them gains */
#define ENDPLAY 100
#endif
#ifndef ENDREVIEW       /* the same for the review, which has no clock */
#define ENDREVIEW 200
#endif
volatile u8 endlim;    /* searches allowed for the last endgame; the robot reads it */
#ifndef BAGPLAYS       /* one tile in the bag: plays to compare, and the seconds they may take */
#define BAGPLAYS 8
#define BAGTIME 60
#endif
/* with less than this on its clock MAGPIE leaves that search out and plays by equity: twice LOWTIME, a minute at least */
#define PEGTIME (LOWTIME < 30 ? 60 : 2 * LOWTIME)
volatile u8 bagtry, bagdone;   /* the last turn: plays to compare, 0 if it was not that kind; how many different tiles there was time for */
static void magpie(void) { static Play p; v_msg("MAGPIE IS THINKING", 3); v_busy(1); nseed = rnd(256); nseed |= rnd(256) << 8; nerf = level; wanted = 1; blanks = blanktry = blank_letters(); endlim = 0; if (!nerf && !inbag) { endlim = ENDPLAY; endtry = 16; endticks = 3600; if (running) { s16 l = G.left[G.turn]; if (l < 8) endlim = 0; else if ((l >> 2) < endlim) endlim = (u8)(l >> 2); endticks = l < 8 ? 0 : (u16)(l > 360 ? 360 : l) * 10; } } bagtry = bagdone = 0; { u8 s = BAGTIME; if (running && G.left[G.turn] < 3 * BAGTIME) s = (u8)(G.left[G.turn] < 0 ? 0 : G.left[G.turn] / 3);
    if (endlim) { endgame(0, endlim); endlim = endused; endticks = 0; } else if (!nerf && inbag == 1 && (!running || G.left[G.turn] >= PEGTIME)) { bagtry = BAGPLAYS; bagdone = onebag(bagtry, G.turn, G.score[G.turn] - G.score[1 - G.turn], (u16)s * 60, 0); } else generate(); } nerf = 0; blanks = 0; v_busy(0); p = top[0]; clock_run(); running = 0; game_commit(&p); }

/* ---- looking back ---- */
static u8 mover(u8 n) { return (u8)(G.turn ^ ((G.n - n) & 1)); }
static void analyze(u8 n) { u8 i; Best *b = best_of(n); v_busy(1); endtry = MAXTOP; endrev = ENDREVIEW; game_analyze(n, NBEST); v_busy(0); b->n = ntop; for (i = 0; i < ntop; i++) b->p[i] = top[i]; best_keep(n); judge_static(n); v_keep(); }
/* one turn on the board: the position before it, and a play from the list laid on it. best: 0 the play made, 1.. the engine's choices */
static void show_play(void) { Best *b = best_of(at); static Play n; if (at >= G.n) { highlight(0); return; } n = best ? b->p[best - 1] : G.t[at].p; hl = 0; shownplay = n; v_board(); highlight(&shownplay); }
static void show_turn(void) { static u8 r[27]; hl = 0; game_goto(at); best = 0; if (at < G.n) { unpack_rack(&G.t[at], r); rack_show(r); } else rack_show(G.rack[you]); if (at < G.n && G.t[at].rank && sim.turn != at) { judge_load(at); if (!sim.n) sim.arms = 0; } show_play(); v_side(); v_msg("", 3); }
/* the five best and the play made, for as long as the person likes */
static void simulate(void) { if (sim.turn != at || !sim.arms || sim.plies != plies) judge_load(at);
  v_msg(T("SIMMING. HOLD B TO STOP", "SIMMING. B STOPS"), 3); v_busy(1); simcut = 0; cutkeys = K_B; { u16 t = v_ticks(); while (sim.n < 9999 && sim_step()) if (sim.n < 4 || (u16)(v_ticks() - t) > 90) { v_side(); t = v_ticks(); } } cutkeys = 0; simcut = 0; v_busy(0);     /* drawing takes time from it: now and then will do */ judge_save(); while (v_pad()) ; held = 0; show_turn(); }
static void review(u8 from) { u8 k; at = from; side = P_MOVES; focus = F_NONE; show_turn();
  for (;;) { k = waitkey(); if ((k & K_R) && at + 1 < G.n) { at++; show_turn(); } if ((k & K_L) && at) { at--; show_turn(); }
    if (at < G.n && G.t[at].rank) { u8 n = best_of(at)->n; if ((k & K_D) && best < n) { best++; show_play(); v_side(); } if ((k & K_U) && best) { best--; show_play(); v_side(); } if (k & K_A) simulate(); }
    else if (k & K_A) { v_msg("ANALYZING", 3); analyze(at); show_turn(); }
    if (k & (K_B | K_S)) return; } }
/* the summary waits for a button, and after a second of quiet goes on with the simulation of the person's turns */
static u8 idle(void) { u8 k, i, n; v_hint(); for (n = 0; ; ) { if ((k = key()) != 0) return k; if (++n < 60) continue; v_busy(1); i = judge_next(); if (i == 255) { v_busy(0); return waitkey(); }
    s_start(); s_str(T("SIMMING TURN ", "SIM TURN ")); s_num(i + 1, 0); s_str(" TO "); s_num(goal, 0); s_str(T(" ITERS", "")); v_msg(line, 3); v_hint(); judge_run(i); v_busy(0); tally(); v_side(); k = v_held(); if (k) { held = k; v_msg("", 3); return k; } } }
static void after(void) { u8 i, k; focus = F_NONE; v_sq(cur); hl = 0; done = todo = 0; for (i = 0; i < G.n; i++) if (mover(i) == you) todo++; tally(); msel = 0; side = P_SUM; phase = 0; v_side(); v_msg(G.score[you] > G.score[1 - you] ? "YOU WIN! PRESS ANY BUTTON TO REVIEW" : G.score[you] < G.score[1 - you] ? "MAGPIE WINS. PRESS ANY BUTTON TO REVIEW" : "A TIE. PRESS ANY BUTTON TO REVIEW", G.score[you] >= G.score[1 - you] ? 1 : 0); waitkey();
  phase = 1; for (i = 0; i < G.n; i++) if (mover(i) == you) { v_msg(T("ANALYZING. HOLD B TO STOP", "ANALYZING. B STOPS"), 3); if (v_pad() & K_B) break; if (!KNOWN(i)) analyze(i); done++; tally(); v_side(); }
  phase = 2; msel = 0; v_msg("", 3); v_side(); v_msg("", 3);
  for (;;) { k = idle(); if ((k & K_U) && msel) { msel--; v_side(); } if ((k & K_D) && msel < sum.nworst) { msel++; v_side(); } if (k & K_A) { review(msel ? sum.worst[msel - 1] : 0); tally(); side = P_SUM; if (msel > sum.nworst) msel = 0; hl = 0; v_board(); v_side(); v_msg("", 3); } if (k & K_S) { if (sure("NEW GAME?")) return; } } }

/* ---- */
static u8 title(void) { static const u8 name[6] = {13, 1, 7, 16, 9, 5}; u8 i, k, o = v_saved(); static Play p; board_clear(); np = 0; focus = F_NONE; for (i = 0; i < 16; i++) p.t[i] = 0; p.dir = ACROSS; p.sq = 0x73; p.len = p.n = 6; for (i = 0; i < 6; i++) p.t[i] = name[i]; hl = &p; for (i = 0; i < 7; i++) { slot[i] = 255; slotused[i] = 0; }
  side = P_TITLE; msel = 0; for (;;) { mitem[0] = T("LAST GAME", "LAST GAME"); mitem[o] = "NEW GAME"; mitem[o + 1] = levels[level]; mitem[o + 2] = firsts[first]; mitem[o + 3] = cnames[clk]; mitem[o + 4] = "OPTIONS"; mtitle = "MAGPIE"; mn = 5 + o;
    if (tick == 0) v_all(); k = menu("MAGPIE", 5 + o, msel); if (k == 255) continue; if (o && !k) { hl = 0; return 1; } k -= o; if (k == 0) break; if (k == 1) level = level == 4 ? 0 : level + 1; if (k == 2) first = first == 2 ? 0 : first + 1; if (k == 3) clk = (clk + 1) & 3; if (k == 4) { options(); msel = 4 + o; } v_keep(); } hl = 0; return 0; }
void app(void) FAR { u8 r; static Play last; you = 0;
  for (;;) { tick = 0; if (title()) game_goto(G.n); else { game_new(tick * 31 + 1, first == 0 ? (u8)(tick & 1) : first - 1); judge_clear(); G.timed = minutes[clk]; G.left[0] = G.left[1] = (s16)G.timed * 60; G.frac[0] = G.frac[1] = 0; } phase = 0; sim.arms = 0; sim.turn = 255; before = v_ticks(); cur = 0x77; down = 0; for (r = 0; r < 7; r++) slot[r] = 255; side = P_HIST; focus = F_NONE; rack_show(G.rack[you]); v_all();
    while (!G.over) { v_keep(); game_ready(); v_side(); running = G.timed != 0; if (G.turn == you) { before = v_ticks(); r = person(); clock_run(); running = 0; if (r == 2) { G.over = 1; break; } last = pv; focus = F_NONE; np = 0; game_commit(&last); } else { focus = F_NONE; magpie(); last = G.t[G.n - 1].p; } if (G.over && G.timed) overtime(); hl = 0; v_board(); highlight(&last); rack_show(G.rack[you]); }
    v_keep(); v_side(); after(); } }
