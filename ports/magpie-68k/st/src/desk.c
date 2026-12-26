/* The game for a computer with keyboard and mouse. It takes the place of common/app.c, which is made for a pad: the same rules, the same review, the same names for what a
   test reads from memory (np, slot, slotused, cur, down, focus, side, msel, blanktry, endlim, ...), but events instead of buttons, and moves entered as in MAGPIEdx (DESKTOP.md) */
#include "desk.h"
#include "limits.h"
#include "magpie68.h"
#ifdef HOST
#include <setjmp.h>
static jmp_buf top_; static u8 why_;
#define CATCH() setjmp(top_)
#define THROW(w) (why_ = (w), longjmp(top_, 1))
#else
static void *top_[5]; static volatile u8 why_;
#define CATCH() __builtin_setjmp(top_)
#define THROW(w) (why_ = (w), __builtin_longjmp(top_, 1))
#endif
#define NEW 1
#define QUIT 2
u8 nolabels, light, nopoints, vowels, clk, hz = 60, kind, cur = 0x77, down, focus, slot[7], slotused[7], sel = 255, side, phase, mn, msel, you, level, first, at, best, done, todo, plies = 2, smallblanks, page; const char *item[14], *mtitle; const Play *hl; Play shownplay; Summary sum;
char line[32]; u8 ln; u16 tick; u8 hidden;
const char *const gradename[5] = {"BEST", "GOOD", "INACCURACY", "MISTAKE", "BLUNDER"};
u8 np, psq[7], ptile[7], pslot[7]; Play pv; static u8 pvr;
u8 arrow, histsel = 255; char box[30]; u8 boxn, boxed, caret;  /* arrow: the typing arrow is on the board, at cur; boxed: the move box holds what was typed there, else what is on the board */
s16 mx, my; u8 shifted, ingame; static u8 modal;
u8 watch, pace, level2, hold, whom, simeach, passed; u16 simto;
static u8 giveup;               /* REVIEW GAME was chosen: this game is over */
u8 mid[14];                     /* what the lines of the title and the options are, for a list that changes (and for the referee) */
static const char *const levels[5] = {"FULL POWER", "RATED 2200", "RATED 1800", "RATED 1400", "RATED 1000"}, *const firsts[3] = {"DRAW FOR FIRST", "YOU START", "MAGPIE STARTS"};
static const char *const cnames[4] = {"UNTIMED", "5 MINUTES", "10 MINUTES", "25 MINUTES"}; static const u8 minutes[4] = {0, 5, 10, 25};

static const char *const paces[4] = {"PACE NORMAL", "PACE FAST", "STEP BY STEP", "PACE SLOW"}; static const u16 stands[4] = {210, 105, 0, 420};
static const char *const simnames[5] = {"SIM 10 ITERS EACH", "SIM 20 ITERS EACH", "SIM 50 ITERS EACH", "SIM 100 ITERS EACH", "SIM WITHOUT END"};

/* ---- text ---- */
void s_start(void) { ln = 0; line[0] = 0; }
void s_ch(char c) { if (ln < 31) line[ln++] = c; line[ln] = 0; }
void s_str(const char *s) { while (*s) s_ch(*s++); }
void s_to(u8 col) { while (ln < col && ln < 31) s_ch(' '); }
void s_num(s16 v, u8 w) { char b[7]; u8 n = 0, neg = 0; u16 u = v < 0 ? -v : v; if (v < 0) neg = 1; do { b[n++] = '0' + u % 10; u /= 10; } while (u); if (neg) b[n++] = '-'; while (w > n) { s_ch(' '); w--; } while (n) s_ch(b[--n]); }
void s_eq(s16 e, u8 w) { static const char t[9] = "01345689"; s16 a = e < 0 ? -e : e; u8 n = a >= 8000 ? 6 : a >= 800 ? 5 : a >= 80 ? 4 : 3; if (e < 0) n++; while (w > n) { s_ch(' '); w--; } if (e < 0) s_ch('-'); s_num(a >> 3, 0); s_ch('.'); s_ch(t[a & 7]); }
void s_name(u8 p) { if (!p && !WATCHED) { s_str("YOU"); return; } s_str("MAGPIE"); if (WATCHED) { s_ch(' '); s_ch('1' + p); } }
/* a play as MAGPIE writes it: 8D TR(AY)NEs */
void s_play(const Play *p, u8 max) { u8 i, q, t, r = p->sq >> 4, c = p->sq & 15, in = 0; (void)max;
  if (p->dir == PASS) { s_str("pass"); return; }
  if (p->dir == EXCHANGE) { s_str("ex "); if (hidden) { s_num(p->n, 0); return; } for (i = 0; i < p->n; i++) s_ch(p->t[i] ? '@' + p->t[i] : '?'); return; }
  if (p->dir == DOWN) s_ch('A' + c); s_ch(r >= 9 ? '[' + (r - 9) : '1' + r); if (p->dir == ACROSS) s_ch('A' + c); s_ch(' ');
  q = p->sq; for (i = 0; i < p->len; i++) { t = p->t[i]; if (!t) { if (!in) { s_ch('('); in = 1; } t = let[0][q]; } else if (in) { s_ch(')'); in = 0; } s_ch((t & BLANK ? '`' : '@') + (t & 31)); q += p->dir ? 16 : 1; } if (in) s_ch(')'); }

/* ---- what the board shows ---- */
static u8 inplay(const Play *p, u8 i) { u8 k; if (p->dir > DOWN) return 0; if (p->dir) { if ((i ^ p->sq) & 15) return 0; if (i < p->sq) return 0; k = (u8)(i - p->sq) >> 4; } else { if ((i ^ p->sq) & 0xF0) return 0; if (i < p->sq) return 0; k = i - p->sq; } return k < p->len ? p->t[k] : 0; }
u8 look(u8 i) { u8 t = let[0][i], k; if (hl && (k = inplay(hl, i)) != 0) { kind = Q_LAST; return k; } if (t) { kind = Q_TILE; return t; } for (k = 0; k < np; k++) if (psq[k] == i) { kind = Q_PEND; return ptile[k]; } kind = Q_EMPTY; return 0; }
static void highlight(const Play *p) { hl = p; v_board(); }
u8 unseen(u8 *c) { static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; u8 i, n = 0, t; for (i = 0; i < 27; i++) c[i] = dist[i] - G.rack[you][i]; for (i = 0; i < 240; i++) if ((t = let[0][i]) != 0) c[t & BLANK ? 0 : t]--; for (i = 0; i < 27; i++) n += c[i]; return n; }

/* ---- the clocks: whoever is to move pays for the time ---- */
u16 v_ticks(void) { return (u16)(m_200() * 3 / 10); }    /* 60 a second */
static u16 before; static u8 running;
static void clock_run(void) { u16 n = v_ticks(), d = n - before; u8 p = G.turn, c = 0; before = n; if (!running) return; d += G.frac[p]; while (d >= hz) { d -= hz; G.left[p]--; c = 1; } G.frac[p] = (u8)d; if (c) v_clocks(); }
/* ten points for each minute over, or part of one */
static void overtime(void) { u8 p; s16 l, pen; for (p = 0; p < 2; p++) { l = G.left[p]; pen = 0; while (l < 0) { l += 60; pen += 10; } G.score[p] -= pen; G.last[p] -= pen; } }

/* ---- keys and the mouse ---- */
static struct { s16 x0, y0, x1, y1; u16 code; } zn[2][40]; static u8 nz[2];
void zones_off(u8 h) { nz[h] = 0; }
void zone(u8 h, u16 x, u16 y, u16 w, u16 hh, u16 code) { u8 n = nz[h]; if (n == 40) return; zn[h][n].x0 = x; zn[h][n].y0 = y; zn[h][n].x1 = x + w; zn[h][n].y1 = y + hh; zn[h][n].code = code; nz[h] = n + 1; }
static u16 translate(const Event *e) { u8 h, i; u16 c = e->ch;
  if (e->type == E_DOWN || e->type == E_UP || e->type == E_MOVE) { mx = e->x; my = e->y; if (e->type == E_MOVE) return M_MOVE; if (e->b) return 0; if (e->type == E_UP) return M_LIFT;
    for (h = 0; h < 2; h++) for (i = 0; i < nz[h]; i++) if (mx >= zn[h][i].x0 && mx < zn[h][i].x1 && my >= zn[h][i].y0 && my < zn[h][i].y1) return zn[h][i].code; return M_PRESS; }
  if (e->type != E_KEY) return 0; shifted = (e->mod & MOD_SHIFT) != 0; if (c >= 'a' && c <= 'z') c -= 32;
  if (e->mod & MOD_CTRL) { if (c >= 'A' && c <= 'Z') { if (shifted && c == 'B') return C_HOME; if (shifted && c == 'F') return C_END; return CTRL(c); } if (c == K68_LEFT) return C_LEFT; if (c == K68_RIGHT) return C_RIGHT; if (c == K68_HOME) return C_HOME; if (c == ',') return K_OPTIONS; if (c == '/') return K68_F1; }
  if (c == K68_HELP) return K68_F1; if (c == K68_UNDO) return K_ESC; if (c == 127) return K_BS; return c; }
static u16 kq[16]; static u8 kshift[16], kin, kout;
static u16 stand_for, stand_at;       /* waitkey gives 0 after so many 60ths, 0 never: the pace of a game that is watched */
static u16 getkey(u8 wait) { Event e; u16 k; for (;;) { clock_run(); tick++; if (kin != kout) { k = kq[kout & 15]; shifted = kshift[kout & 15]; kout++; return k; } k = m_event(&e) ? translate(&e) : 0; if (k || !wait) return k; if (stand_for && (u16)(v_ticks() - stand_at) >= stand_for) return 0; } }
/* while the engine works: keys are put by; Escape, or any key where it says so, stops it. Called some hundred times a second */
u8 thinking; static u8 canstop; static u16 deadline; static u8 timed_; volatile u8 cutshort; static u32 beat;
static void watched_msg(void) { if (hold) v_msg("PAUSED", 3); else { s_start(); s_name(G.turn); s_str(lay->panw > 180 ? " IS THINKING" : " THINKS"); v_msg(line, 3); } }
static void put_by(void) { Event e; u16 k; while (m_event(&e)) { k = translate(&e); if (!k || k == M_MOVE || k == M_PRESS || k == M_LIFT) continue; if (canstop && k == K_ESC) { simcut = 1; cutshort = 2; continue; }
    if (WATCHED && !phase && !G.over) { if ((k == ' ' || k == CTRL('P')) && pace != PACE_STEP) { hold ^= 1; watched_msg(); v_hint(); continue; } if (k != K_ENTER) v_msg("ONE MOMENT", 3); }      /* what is asked for is done when the play is found */
    if (cutkeys) simcut = 1; if ((u8)(kin - kout) < 16) { kq[kin & 15] = k; kshift[kin & 15] = shifted; kin++; } } }
void think_tick(void) { u32 n; if (m_waiting()) put_by(); n = m_200(); if (n - beat < 20) return; beat = n; clock_run(); if (timed_ && (s16)(v_ticks() - deadline) >= 0) { simcut = 1; if (!cutshort) cutshort = 1; } v_work(); }
u8 v_held(void) { return m_waiting(); }
void v_busy(u8 on) { thinking = on; v_work(); }

static u16 waitkey(void); static void rack_view(void); static u8 drag; static void drag_end(u8 drop);
static void show(u8 p) { side = p; v_side(); }
/* The list beneath it, a menu's or the summary's, is as it was when it is gone; only the title wants to know the line chosen in msel. under: that menu's lines, where a question comes over one */
static const char **under;
static u8 menu(const char *title, u8 n, u8 start) { u8 was = side, i, o, ms = msel, mw = mn; const char *mt = mtitle; u16 k; mtitle = title; mn = n; msel = start; if (was == P_TITLE) v_side(); else show(P_MENU); modal++;
  for (;;) { k = waitkey(); o = msel; i = 255; if (k == K68_UP) msel = msel ? msel - 1 : n - 1; else if (k == K68_DOWN) msel = msel + 1 < n ? msel + 1 : 0; else if (k == K_ENTER || k == ' ') i = msel; else if (k >= ITEM && k < ITEM + n) i = msel = (u8)(k - ITEM);
    else if (k == K_ESC || k == K68_F1 + 9) { i = 254; } if (o != msel) { v_item(o); v_item(msel); } if (i != 255) { modal--; mtitle = mt; mn = mw; if (under) { for (o = 0; o < 14; o++) item[o] = under[o]; under = 0; } if (was != P_TITLE) { msel = ms; show(was); } return i == 254 ? 255 : i; } } }
/* NEW GAME with turns played: 0 to go on */
#define NG_NEW 1
#define NG_REVIEW 2
static u8 newgame(void) { u8 k; if (!G.n) return NG_NEW; item[0] = "YES, NEW GAME"; item[1] = "REVIEW GAME"; item[2] = "CONTINUE GAME"; k = menu("NEW GAME?", 3, 0); return k < 2 ? k + 1 : 0; }
static void ending(u8 r) { if (r == NG_NEW) THROW(NEW); if (r == NG_REVIEW) giveup = 1; }
static u8 sure(const char *t) { item[0] = "NO"; item[1] = "YES"; return menu(t, 2, 0) == 1; }
static u8 sure_quit(void) { const char *it[14]; u8 i; for (i = 0; i < 14; i++) it[i] = item[i]; under = it; return sure("QUIT?"); }
/* saved without being asked: after every move on a hard disk; on a floppy, where it takes seconds, when a game is over. If it cannot be done the person hears of it once in a game, and again on leaving */
static u8 nosave; static u8 put_away(void); void save_auto(void) { u8 hard = m_hard(), r; if (!hard && !G.over) return; if (G.over) { boxn = boxed = caret = 0; arrow = 0; v_box(); } for (;;) { r = hard ? save_write() : put_away(); if (r) nosave = 0; if (r || nosave) break; v_msg("CANNOT SAVE: DISK FULL OR PROTECTED?", 2); item[0] = "TRY AGAIN"; item[1] = "GO ON UNSAVED"; if (menu("NOT SAVED", 2, 0)) { nosave = 1; break; } } if (!hard || !r) v_msg("", 3); }
static void arrange(void);
static void options(void) { static const char *const ln_[2] = {"LABELS ON", "LABELS OFF"}, *const tn[2] = {"COLORS DARK", "COLORS LIGHT"}, *const pn[2] = {"POINTS ON", "POINTS OFF"}, *const on_[2] = {"RACK A TO Z", "VOWELS FIRST"}, *const bn[2] = {"BLANKS UPPER CASE", "BLANKS LOWER CASE"}, *const sn[2] = {"PLAYS WITH BRACKETS", "PLAYS STYLED"}, *const pl[4] = {"SIM 1 PLY", "SIM 2 PLIES", "SIM 3 PLIES", "SIM 4 PLIES"}, *const mo[3] = {"", "640x200, 4 COLORS", "320x200, 16 COLORS"};
#define LINE(i, s) { mid[n] = i; item[n++] = s; }
  u8 k = 0, n; for (;;) { n = 0; LINE(20, ln_[nolabels]) LINE(21, tn[light]) LINE(22, pn[nopoints]) LINE(23, bn[smallblanks]) if (d_styles()) LINE(25, sn[d_styled]) LINE(24, on_[vowels]) LINE(26, pl[plies - 1]) LINE(27, simnames[simeach]) if (screenmode) LINE(28, mo[screenmode]) LINE(29, "BACK") k = menu("OPTIONS", n, k); if (k == 255) break; n = mid[k];
    if (n == 20) { nolabels ^= 1; v_board(); } else if (n == 21) { light ^= 1; v_theme(); } else if (n == 22) { nopoints ^= 1; v_board(); v_rack(); } else if (n == 23) { smallblanks ^= 1; v_board(); } else if (n == 24) { vowels ^= 1; arrange(); v_rack(); } else if (n == 25) d_styled ^= 1; else if (n == 26) { plies = plies == 4 ? 1 : plies + 1; passed = 0; } else if (n == 27) { simeach = simeach == 4 ? 0 : simeach + 1; passed = 0; } else if (n == 28) { scr_open(3 - screenmode); v_all(); } else break; } }
#undef LINE
static void help(void) { u8 was = side, f = focus; u16 k; modal++; page = 0; show(P_KEYS); do { k = waitkey(); if (k == K_ENTER || k == ' ' || k == K68_F1 || k == K68_RIGHT || k == K68_LEFT) { page = page + 1 < PAGES ? page + 1 : 0; v_side(); } } while (k != K_ESC); modal--; focus = f; show(was); }
static void pause_(void) { u8 r = running, was = side; u16 k; clock_run(); running = 0; modal++; mtitle = "PAUSED"; mn = 1; msel = 0; item[0] = "GO ON"; side = P_MENU; v_side(); do k = waitkey(); while (k != K_ENTER && k != ' ' && k != K_ESC && k != ITEM && k != CTRL('P')); modal--; before = v_ticks(); running = r; show(was); }
extern u8 saving; static u8 put_away(void) { u8 r; v_msg("SAVING", 3); saving = 1; v_hint(); clock_run(); r = save_write(); before = v_ticks(); saving = 0; hintstale = 1; return r; }
/* until it is done, or given up: 0 */
static u8 insist(u8 (*f)(void), const char *no) { while (!f()) { v_msg("CANNOT SAVE: DISK FULL OR PROTECTED?", 2); item[0] = "TRY AGAIN"; item[1] = no; if (menu("NOT SAVED", 2, 0) == 1) return 0; } return 1; }
static void save_now(void) { u8 r = put_away(); v_msg(r ? "SAVED" : "CANNOT SAVE: DISK FULL OR PROTECTED?", r ? 1 : 2); }
static u16 waitkey(void) { u16 k; for (;;) { v_hint(); k = getkey(1); if (!k) return 0; stand_for = 0;
    if (k == CTRL('Q')) { if (modal > 1) continue; if (drag) drag_end(0); if (!ingame || sure_quit()) THROW(QUIT); goto done; } if (modal) return k;
    if (drag && (k == K68_F1 || k == K_OPTIONS || k == CTRL('S') || k == CTRL('N') || k == CTRL('P'))) drag_end(0);      /* the button may be let go while something else is on the panel */
    if (k == K68_F1) { help(); goto done; } if (k == K_OPTIONS) { options(); goto done; } if (!ingame) return k;
    if (k == CTRL('S')) { save_now(); goto done; } if (k == CTRL('N')) { if (phase || G.over) THROW(NEW); ending(newgame()); if (giveup) return K_ESC; goto done; } if (k == CTRL('P') && running) { pause_(); continue; } return k;
    done: if (WATCHED && ingame && !phase) return M_MOVE; } }        /* the pace of a watched game is looked at again */

/* ---- the rack ---- */
/* its order: letters, blanks, gaps, or vowels before the rest. Tiles laid on the board stay laid */
static u8 place_of(u8 t) { if (t == 255) return 99; if (!t) return 98; return vowels && !(t == 1 || t == 5 || t == 9 || t == 15 || t == 21) ? t + 32 : t; }
static void swap_slots(u8 i, u8 j) { u8 t, k; t = slot[i]; slot[i] = slot[j]; slot[j] = t; t = slotused[i]; slotused[i] = slotused[j]; slotused[j] = t; for (k = 0; k < np; k++) if (pslot[k] == i) pslot[k] = j; else if (pslot[k] == j) pslot[k] = i; if (sel == i) sel = j; else if (sel == j) sel = i; }
static void arrange(void) { u8 i, j; for (i = 1; i < 7; i++) for (j = i; j && place_of(slot[j - 1]) > place_of(slot[j]); j--) swap_slots(j, j - 1); }
static void rack_show(const u8 *r) { u8 i, j, n = 0; for (i = 1; i < 28; i++) { u8 t = i == 27 ? 0 : i; for (j = 0; j < r[t]; j++) if (n < 7) slot[n++] = t; } while (n < 7) slot[n++] = 255; for (i = 0; i < 7; i++) slotused[i] = 0; sel = 255; arrange(); v_rack(); }
static void rack_view(void) { rack_show(G.rack[you]); }
static void mix(void) { u8 i, j; u16 r = (u16)m_200(); sel = 255; for (i = 6; i; i--) { r = r * 25173u + 13849u; j = (u8)((r >> 8) % (i + 1)); if (i != j) swap_slots(i, j); } v_rack(); }
static void move_slot(u8 from, u8 to) { while (from < to) { swap_slots(from, from + 1); from++; } while (from > to) { swap_slots(from, from - 1); from--; } }
static u8 find_slot(u8 t) { u8 i; for (i = 0; i < 7; i++) if (slot[i] == t && !slotused[i]) return i; return 255; }
/* the tile for a letter typed: its own, or the blank; with Shift the blank before its own. 255 if there is neither */
static u8 slot_for(u8 letter, u8 asblank) { u8 a = find_slot(letter), b = find_slot(0); return asblank ? b != 255 ? b : a : a != 255 ? a : b; }

/* ---- the move being entered ---- */
static u8 open_at(u8 i) { u8 k; if (let[0][i]) return 0; for (k = 0; k < np; k++) if (psq[k] == i) return 0; return 1; }
static u8 onb(u8 i) { return (i & 15) < 15 && i < 240; }
static void put_down(u8 s, u8 i, u8 t) { if (np == 7) return; psq[np] = i; ptile[np] = t; pslot[np++] = s; slotused[s] = 1; if (sel == s) sel = 255; v_sq(i); }
static void take_up(u8 k) { u8 i = psq[k]; slotused[pslot[k]] = 0; for (np--; k < np; k++) { psq[k] = psq[k + 1]; ptile[k] = ptile[k + 1]; pslot[k] = pslot[k + 1]; } v_sq(i); }
static void preview(void) { pvr = E_LINE; if (np) pvr = check_play(psq, ptile, np, &pv);
  if (!np) v_msg("", 3); else if (pvr == E_LINE) v_msg("NOT IN ONE LINE", 3); else if (pvr == E_GAP) v_msg("THERE IS A GAP", 3); else if (pvr == E_TOUCH) v_msg(onboard ? "MUST TOUCH A TILE" : "MUST COVER THE CENTER", 3);
  else { s_start(); s_num(pv.score, 0); s_str(" POINTS"); v_msg(line, 0); } }
/* the board has changed by hand: the box shows it */
static void entered(void) { u8 i; if (focus == F_SWAP) focus = F_BOARD; boxed = boxn = 0; v_rack(); preview(); if (np && pvr != E_LINE && pvr != E_GAP && pvr != E_TOUCH) { s_start(); s_play(&pv, 31); for (i = 0; i < ln && i < 29; i++) box[boxn++] = line[i]; } box[boxn] = 0; v_box(); }
static void set_arrow(u8 on, u8 i) { u8 o = cur; arrow = on; if (on) cur = i; v_sq(o); v_sq(cur); caret = !on; v_box(); }
static void take_all(void) { u8 i; while (np) take_up(np - 1); for (i = 0; i < 7; i++) slotused[i] = 0; }     /* the marks of an exchange too */
static void clear_move(void) { sel = 255; take_all(); if (arrow) set_arrow(0, cur); entered(); }
/* the arrow to the next open square, n: 1 on, or -1 back; at the edge it goes away or stays */
static void step(s8 n, u8 leave) { u8 i = cur; for (;;) { s8 d = down ? 16 : 1; if (n < 0 && !(down ? i >> 4 : i & 15)) return; i += n < 0 ? -d : d; if (!onb(i)) { if (leave) set_arrow(0, cur); return; } if (open_at(i)) { set_arrow(1, i); return; } } }
volatile u8 asking;
static u8 pick_letter(void) { u16 k; u8 was = side; modal++; asking = 1; v_msg("THE BLANK IS WHICH LETTER?", 1); show(P_LETTERS); for (;;) { k = waitkey(); if (k > LETTER && k <= LETTER + 26) k = k - LETTER + '@'; if (k == K_ESC || (k >= 'A' && k <= 'Z')) { asking = 0; modal--; show(was); return k == K_ESC ? 0 : (u8)(k - '@'); } } }
static void lay_tile(u8 s, u8 i) { u8 t = slot[s], a; if (t == 255 || slotused[s] || !open_at(i)) return; if (!t) { a = pick_letter(); if (!a) { sel = 255; v_rack(); preview(); return; } t = a | BLANK; } put_down(s, i, t); if (arrow && cur == i) step(1, 1); entered(); }
static void type_letter(u8 l) { u8 s = slot_for(l, shifted); if (s == 255) return; put_down(s, cur, slot[s] ? l : l | BLANK); step(1, 1); entered(); }

/* ---- the move box ---- */
#define W_NONE 0
#define W_PLAY 1
#define W_EX 2
#define W_PASS 3
static u8 wants, marks; static const char *wrong; static u8 up(u8 c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
static u8 word_is(u8 i, u8 e, const char *w) { for (; i < e && *w; i++, w++) if (up(box[i]) != *w) return 0; return i == e && !*w; }
/* reads the box: puts its tiles on the board, or marks those to exchange. Sets wants, and wrong to what is the matter */
static void read_box(void) { u8 i = 0, e, j, r = 0, c, d, q, s; static char miss[] = "YOU HAVE NO  "; take_all(); for (j = 0; j < 7; j++) slotused[j] = 0; marks = 0; wants = W_NONE; wrong = 0; while (box[i] == ' ') i++; for (e = i; e < boxn && box[e] != ' '; e++) ; if (e == i) return;
  if (word_is(i, e, "PASS")) { wants = W_PASS; return; }
  if (word_is(i, e, "EX") || word_is(i, e, "EXCH") || word_is(i, e, "EXCHANGE")) { wants = W_EX; for (i = e; i < boxn; i++) { c = up(box[i]); if (c == ' ') continue; s = c == '?' ? find_slot(0) : c >= 'A' && c <= 'Z' ? find_slot(c - '@') : 255; if (s == 255) { miss[12] = c; wrong = miss; return; } slotused[s] = 1; marks++; } return; }
  wrong = "8D WORD, H8 WORD, ex ABC OR pass"; c = up(box[i]); d = 0; if (c >= 'A' && c <= 'O') { d = 1; q = c - 'A'; i++; } else q = 255; if (i == e || box[i] < '0' || box[i] > '9') return; while (i < e && box[i] >= '0' && box[i] <= '9') { r = r * 10 + box[i++] - '0'; if (r > 15) return; } if (!r) return; if (!d) { if (i == e) return; c = up(box[i++]); if (c < 'A' || c > 'O') return; q = c - 'A'; } if (i != e) return;
  q |= (u8)(r - 1) << 4; wants = W_PLAY; wrong = 0; for (; i < boxn; i++) { u8 raw = box[i]; c = up(raw); if (c == ' ' || c == '(' || c == ')') continue; if (!onb(q)) { wrong = "IT RUNS OFF THE BOARD"; return; }
    if (let[0][q]) { if (c != '.' && c - '@' != (let[0][q] & 31)) { wrong = "ANOTHER TILE IS THERE"; return; } } else { if (c < 'A' || c > 'Z') { wrong = "NO TILE IS THERE TO USE"; return; } s = slot_for(c - '@', raw >= 'a'); if (s == 255) { miss[12] = c; wrong = miss; return; } put_down(s, q, slot[s] ? c - '@' : (c - '@') | BLANK); }
    q += d ? 16 : 1; } }
static void box_changed(void) { u8 ex; box[boxn] = 0; boxed = boxn != 0; read_box(); ex = wants == W_EX; focus = ex ? F_SWAP : F_BOARD; v_rack(); if (np) preview(); else v_msg("", 3); v_box(); }
static void type_box(char c) { if (np && !boxed) { v_msg("ENTER PLAYS THIS, ESC TAKES IT BACK", 3); return; } if (boxn >= 28 || (c == ' ' && !boxn)) return; if (!boxed) { boxn = 0; sel = 255; } box[boxn++] = c >= 'A' && c <= 'Z' && shifted ? c + 32 : c; box_changed(); }
static u8 try_play(void) { u8 i; if (!np) return 0; pvr = check_play(psq, ptile, np, &pv); if (pvr == OK) return 1; if (pvr != E_WORD) { preview(); return 0; } if (pv.len < 2) { v_msg("ONE TILE IS NOT A WORD", 2); return 0; } s_start(); for (i = 0; i < 16 && badword[i]; i++) s_ch('@' + badword[i]); s_str(" IS NOT A WORD"); v_msg(line, 2); return 0; }
static void no_tiles(u8 d) { u8 i; for (i = 0; i < 16; i++) pv.t[i] = 0; pv.dir = d; pv.sq = pv.len = pv.n = 0; pv.score = pv.eq = 0; }
static u8 few(void) { if (G.nbag >= 7) return 0; v_msg("TOO FEW TILES IN THE BAG TO EXCHANGE", 2); return 1; }
/* the marked tiles go */
static u8 exchange(void) { u8 i, n = 0; if (few()) return 0; no_tiles(EXCHANGE); for (i = 0; i < 7; i++) if (slotused[i]) pv.t[n++] = slot[i]; if (!n) { v_msg("WHICH TILES?", 2); return 0; } pv.len = pv.n = n; pv.eq = leave_after(&pv); return 1; }
/* enter: 1 if the move in pv is to be made */
static u8 enter(void) { if (!boxed) { if (np) return try_play(); v_msg("NO MOVE YET. F1 SHOWS HOW", 3); return 0; } if (wrong) { v_msg(wrong, 2); return 0; } if (wants == W_PASS) { no_tiles(PASS); return 1; } if (wants == W_EX) return exchange(); if (np) return try_play(); v_msg("WHICH WORD?", 2); return 0; }
/* marking tiles to exchange, by click or letter */
static u8 swap_tiles(void) { u16 k; u8 i, r = 0; if (few()) return 0; clear_move(); focus = F_SWAP; v_msg("MARK TILES BY CLICK OR LETTER", 1);
  for (;;) { s_start(); s_str("ex "); for (i = 0; i < 7; i++) if (slotused[i]) s_ch(slot[i] ? '@' + slot[i] : '?'); for (i = 0; i < ln; i++) box[i] = line[i]; box[boxn = ln] = 0; v_box(); k = waitkey(); i = 255;
    if (k == M_PRESS) { i = d_hit(mx, my); i = i >= 225 && i < 232 ? i - 225 : 255; } else if ((k >= 'A' && k <= 'Z') || k == '?') { u8 t = k == '?' ? 0 : (u8)(k - '@'); i = find_slot(t); if (i == 255) for (i = 6; i != 255 && slot[i] != t; i--) ; } else if (k == K_BS) { for (i = 6; i != 255 && !slotused[i]; i--) ; }
    else if (k == K_ESC || k == K68_F1 + 1) break; else if (k == K_ENTER) { r = exchange(); if (r) break; } if (i != 255 && slot[i] != 255) { slotused[i] ^= 1; v_rack(); } }
  if (!r) for (i = 0; i < 7; i++) slotused[i] = 0; focus = F_BOARD; boxn = 0; entered(); return r; }

/* ---- dragging ---- */
static u8 dfrom, daim = 255; static s16 dx0, dy0;       /* drag: 1 pressed, 2 moving; dfrom: 0-6 the rack, 16 + k a tile put down; daim: a square, or 0xF0 + a gap in the rack */
u8 aim(void) { return drag == 2 ? daim : 255; }
static u8 target(void) { u8 h = d_hit(mx, my), i; if (h < 225) { i = (u8)((h / 15) << 4 | h % 15); return open_at(i) ? i : 255; } if (my >= (s16)lay->ry - 3 && mx < (s16)lay->panx && mx >= (s16)lay->rx - 8 && mx < (s16)(lay->rx + 7 * lay->rp + 8)) { s16 x = mx - lay->rx + lay->rp / 2; if (x < 0) x = 0; i = (u8)((u16)x / lay->rp); return 0xF0 + (i > 7 ? 7 : i); } return 255; }
static void set_aim(u8 a) { u8 o = daim; if (a == o) return; daim = a; if (o < 0xF0) v_sq(o); else if (o != 255) v_gap(o - 0xF0, 0); if (a < 0xF0) v_sq(a); else if (a != 255 && dfrom < 7) v_gap(a - 0xF0, 1); }
static void drag_end(u8 drop) { u8 a = daim, f = dfrom; if (drag == 2) set_aim(255); else drop = 0; drag = 0; if (!drop || a == 255) { sel = 255; v_rack(); return; } sel = 255;
  if (f < 7) { if (a < 0xF0) lay_tile(f, a); else { a -= 0xF0; if (a > f) a--; move_slot(f, a); sel = 255; v_rack(); } }
  else { f -= 16; if (a < 0xF0) { u8 o = psq[f]; psq[f] = a; v_sq(o); v_sq(a); if (arrow && cur == a) step(1, 1); entered(); } else { take_up(f); entered(); } } }
static void click_square(u8 i) { u8 k; for (k = 0; k < np; k++) if (psq[k] == i) { take_up(k); entered(); return; } if (let[0][i]) return; if (sel != 255) { k = sel; sel = 255; lay_tile(k, i); v_rack(); return; }
  if (arrow && cur == i) { if (!down) { down = 1; set_arrow(1, i); } else { down = 0; set_arrow(0, i); } return; } if (!arrow) down = 0; if (boxed) { take_all(); entered(); } set_arrow(1, i); }
static void press(void) { u8 h = d_hit(mx, my), i, k; if (focus == F_SWAP && h < 232) { take_all(); entered(); } dx0 = mx; dy0 = my; drag = 0; if (h < 225) { i = (u8)((h / 15) << 4 | h % 15); for (k = 0; k < np; k++) if (psq[k] == i) { drag = 1; dfrom = 16 + k; return; } click_square(i); } else if (h < 232 && slot[h - 225] != 255 && !slotused[h - 225]) { drag = 1; dfrom = h - 225; } }
static void lift(void) { if (drag == 2) { set_aim(target()); drag_end(1); return; } if (drag != 1) return; drag = 0; if (dfrom < 7) { sel = sel == dfrom ? 255 : dfrom; v_rack(); } else click_square(psq[dfrom - 16]); }
static void moved(void) { s16 a = mx - dx0, b = my - dy0; if (a < 0) a = -a; if (b < 0) b = -b; if (drag == 1 && a + b >= 5) { drag = 2; daim = 255; if (boxed) { boxed = 0; } if (dfrom < 7) { sel = dfrom; v_rack(); } } if (drag == 2) set_aim(target()); }

/* ---- the history: a move made before, shown on the board ---- */
static Play lastplay;
static void hist(u16 k) { u8 o = histsel; if (!G.n) return; if (k == CTRL('B')) { if (o == 255) o = G.n - 1; else if (o) o--; } else if (k == CTRL('F')) { if (o == 255) return; o = o + 1 < G.n ? o + 1 : 255; } else if (k == C_HOME) o = 0; else if (k == C_END) o = 255; else o = (u8)(k - ITEM); if (o != 255 && o >= G.n) return; if (o == histsel && k >= ITEM) o = 255; histsel = o; highlight(o == 255 ? &lastplay : &G.t[o].p); v_side(); }

static void tiles(void) { u16 k; modal++; show(P_UNSEEN); while ((k = waitkey()) != K_ESC && k != K_ENTER && k != ' ') ; modal--; show(P_HIST); }
/* ---- the person's turn ---- */
/* returns 1 with the play in pv, 2 when the game is given up */
static u8 person(void) { u8 m, i; u16 k; np = 0; arrow = 0; down = 0; boxn = boxed = 0; box[0] = 0; caret = 1; histsel = 255; drag = 0; focus = F_BOARD; rack_view(); v_side(); v_box(); v_msg("YOUR TURN", 1);
  for (;;) { if (giveup) { clear_move(); return 2; } k = waitkey(); if (giveup) continue; if (drag && k != M_MOVE && k != M_LIFT) { m = drag; drag_end(0); if (k == K_ESC && m == 2) continue; }
    if (k == M_MOVE) { if (drag) moved(); } else if (k == M_LIFT) lift(); else if (k == M_PRESS) press();
    else if (k == K_ENTER) { if (enter()) return 1; } else if (k == K_ESC) { focus = F_BOARD; clear_move(); if (histsel != 255) hist(C_END); }
    else if (k == K_BS) { if (boxed) { boxn--; box_changed(); } else if (np) { i = psq[np - 1]; take_up(np - 1); set_arrow(1, i); entered(); } else if (arrow) step(-1, 0); }
    else if (k == K_TAB || (k >= K68_UP && k <= K68_RIGHT)) {
      if (np) { if (k == K68_DOWN) clear_move(); else if (k == K_TAB && arrow) { down ^= 1; set_arrow(1, cur); } continue; }
      if (boxed) continue; if (!arrow) { for (i = 0x77; !open_at(i); ) i = (i & 15) < 14 ? i + 1 : (i | 15) < 239 ? (i & 0xF0) + 16 : 0; set_arrow(1, i); continue; }
      if (k == K_TAB) { down ^= 1; set_arrow(1, cur); continue; } { u8 d = down; down = k == K68_UP || k == K68_DOWN; i = cur; step(k == K68_UP || k == K68_LEFT ? -1 : 1, 0); down = d; v_sq(cur); } }
    else if (k == ' ' && arrow) { i = cur; step(1, 0); } else if (k == '?' && arrow) { i = find_slot(0); if (i != 255) lay_tile(i, cur); }
    else if (k >= 'A' && k <= 'Z' && arrow) type_letter((u8)(k - '@')); else if (!arrow && ((k >= 'A' && k <= 'Z') || (k >= '0' && k <= '9') || k == ' ' || k == '.' || k == '?' || k == '(' || k == ')')) type_box((char)k);
    else if (k == CTRL('J')) mix(); else if (k == CTRL('K')) { arrange(); v_rack(); }
    else if (k == C_LEFT || k == C_RIGHT) { if (sel == 255) { for (i = 0; i < 7 && (slot[i] == 255 || slotused[i]); i++) ; if (i < 7) sel = i; } else { i = sel; if (k == C_LEFT ? i > 0 : i < 6) { swap_slots(i, k == C_LEFT ? i - 1 : i + 1); } } v_rack(); }
    else if (k == CTRL('B') || k == CTRL('F') || k == C_HOME || k == C_END || (k >= ITEM && k < ITEM + MAXTURNS)) hist(k);
    else if (k == K68_F1 + 1) { if (swap_tiles()) return 1; }
    else if (k == K68_F1 + 9) { m = 0; i = np != 0; if (i) item[m++] = "PLAY"; item[m++] = "EXCHANGE"; item[m++] = "PASS"; item[m++] = "UNSEEN TILES"; item[m++] = "MIX RACK"; item[m++] = "SORT RACK"; item[m++] = "OPTIONS"; item[m++] = "KEYS"; item[m++] = "SAVE"; item[m++] = "NEW GAME"; m = menu("YOUR TURN", m, 0); if (m == 255) continue; if (i && !m) { if (try_play()) return 1; continue; } m -= i;
      if (m == 0) { if (swap_tiles()) return 1; } else if (m == 1) { if (!sure("PASS?")) continue; clear_move(); no_tiles(PASS); return 1; } else if (m == 2) tiles(); else if (m == 3) mix(); else if (m == 4) { arrange(); v_rack(); } else if (m == 5) options(); else if (m == 6) help(); else if (m == 7) save_now(); else ending(newgame()); } } }

/* ---- MAGPIE against itself ---- */
/* It thinks first; then the last play stands for the pace chosen, counted from when it was made: a slow machine's thinking is part of that time, and on a fast one there is still time to read.
   The clocks run only while it thinks */
static u16 lit;                 /* when the last play was made */
volatile u8 standing;           /* it waits (the referee looks) */
/* 1: on to the next play at once */
static u8 watch_menu(void) { u8 k = 0; for (;;) { item[0] = pace == PACE_STEP ? "NEXT PLAY" : hold ? "GO ON" : "PAUSE"; item[1] = paces[pace]; item[2] = "UNSEEN TILES"; item[3] = "OPTIONS"; item[4] = "KEYS"; item[5] = "SAVE"; item[6] = "NEW GAME"; k = menu("WATCHING", 7, k); if (k != 1) break; pace = (pace + 1) & 3; if (pace == PACE_STEP) hold = 0; }
  if (!k) { if (pace == PACE_STEP) return 1; hold ^= 1; return !hold; } if (k == 2) tiles(); else if (k == 3) options(); else if (k == 4) help(); else if (k == 5) save_now(); else if (k == 6) ending(newgame()); return 0; }
/* until the next play is due, or asked for */
static void stand(void) { u16 k, d; u8 says = 255, m; histsel = 255; standing = 1; for (;;) { if (giveup) break; m = histsel != 255 ? 2 : hold; if (m != says) { says = m; if (m == 2) { s_start(); s_str("TURN "); s_num(histsel + 1, 0); v_msg(line, 3); } else v_msg(m ? "PAUSED" : "", 3); }
    stand_for = 0; if (!m && pace != PACE_STEP) { d = v_ticks() - lit; if (d >= stands[pace] && kin == kout) break; stand_at = v_ticks(); stand_for = d < stands[pace] ? stands[pace] - d : 1; }
    k = waitkey(); if (giveup || (!k && kin == kout)) break; if (k == M_MOVE || k == M_PRESS || k == M_LIFT || !k) continue;
    if (k == CTRL('B') || k == CTRL('F') || k == C_HOME || k == C_END || (k >= ITEM && k < ITEM + MAXTURNS)) { hist(k); says = 255; } else if (histsel != 255 && (k == K_ESC || k == K_ENTER || k == ' ')) hist(C_END);
    else if (k == ' ' || k == CTRL('P')) { if (pace == PACE_STEP || !(hold ^= 1)) break; } else if (k == K_ENTER || k == K68_RIGHT) { if (pace != PACE_STEP) hold = 1; break; } else if (k == K68_F1 + 9) { if (watch_menu()) break; says = 255; }
    lit = v_ticks(); }
  standing = stand_for = 0; if (histsel != 255) hist(C_END); }

/* ---- MAGPIE's turn ---- */
volatile u8 blanktry, endlim, bagtry, bagdone;  /* how the last turn was thought out: the referee does the same again. cutshort: 1 the clock cut it short, 2 Escape */
static u8 blank_letters(void) { s16 l = G.left[G.turn]; u8 low = LOWTIME; if (!running || (!rk[0] && (inbag || !orack[0]))) return 0; if (rk[0] > 1) low += low >> 1; if (l < low) return 1; l -= low; if (l < low) return 4; l -= low; if (l < low) return 8; return rk[0] > 1 && l < TWOBLANKS ? 12 : 0; }
static void magpie(void) { static Play p; s16 l = G.left[G.turn]; u16 s = BAGTIME; if (WATCHED) watched_msg(); else v_msg("MAGPIE IS THINKING", 3); canstop = 1; cutshort = 0; simcut = cutkeys = 0; v_busy(1); v_hint(); nseed = rnd(256); nseed |= rnd(256) << 8; nerf = WATCHED && G.turn ? level2 : level; wanted = 1; blanks = blanktry = blank_letters(); endlim = bagtry = bagdone = 0; endticks = 0; timed_ = 0;
  if (running) { u16 t = l > 1000 ? 60000 : l < 4 ? 120 : (u16)(l - 2) * 60; deadline = v_ticks() + (t > 30000 ? 30000 : t); timed_ = 1; }     /* the last word: whatever it is doing, two seconds are kept */
  if (!nerf && !inbag) { endlim = ENDPLAY; endtry = 16; endticks = 3600; if (running) { if (l < 8) endlim = 0; else if ((l >> 2) < endlim) endlim = (u8)(l >> 2); endticks = l < 8 ? 0 : (u16)(l > 360 ? 360 : l) * 10; } }
  if (running && l < 3 * BAGTIME) s = l < 0 ? 0 : l / 3;
  if (endlim) { endgame(0, endlim); endlim = endused; endticks = 0; } else if (!nerf && inbag == 1 && (!running || l >= PEGTIME)) { bagtry = BAGPLAYS; bagdone = onebag(bagtry, G.turn, G.score[G.turn] - G.score[1 - G.turn], s * 60, 0); } else generate();
  timed_ = 0; if (simcut) { simcut = 0; canstop = 0; if (endlim || bagtry || top[0].dir > DOWN) { game_ready(); blanks = 1; wanted = 1; generate(); } endlim = bagtry = bagdone = 0; } nerf = 0; blanks = 0; canstop = 0; v_busy(0); p = top[0]; clock_run(); running = 0; if (WATCHED) { stand(); if (giveup) return; } game_commit(&p); v_msg("", 3); }

/* ---- looking back ---- */
u8 mover(u8 n) { return (u8)(G.turn ^ ((G.n - n) & 1)); }
u8 ours(u8 i) { return WATCHED || !mover(i); }          /* the turns that are judged */
/* 0 if a key stopped it */
static u8 analyze(u8 n, u8 deep) { u8 i, o, was = you; Best *b = best_of(n); canstop = 1; cutshort = 0; simcut = 0; v_busy(1); v_hint(); endtry = deep ? MAXTOP : 16; endrev = deep ? ENDDEEP : ENDREVIEW; blanks = 0; o = G.t[n].rank; game_analyze(n, NBEST); v_busy(0); canstop = 0; if (simcut) { simcut = 0; G.t[n].rank = o; return 0; } b->n = ntop; for (i = 0; i < ntop; i++) b->p[i] = top[i]; best_keep(n); you = mover(n); judge_static(n); you = was; return 1; }
/* one turn on the board: the position before it, and a play from the list laid on it. best: 0 the play made, 1.. the engine's choices */
static void show_play(void) { Best *b = best_of(at); if (at >= G.n) { highlight(0); return; } shownplay = best ? b->p[best - 1] : G.t[at].p; highlight(&shownplay); }
static u8 stay; static void show_turn(void) { static u8 r[27]; hl = 0; you = mover(at); game_goto(at); best = stay; stay = 0; if (at < G.n) { unpack_rack(&G.t[at], r); rack_show(r); } else rack_view(); if (at < G.n && G.t[at].rank && (sim.turn != at || !sim.arms || sim.plies != plies)) { judge_load(at); if (!sim.n) sim.arms = 0; } show_play(); v_side(); v_msg("", 3); }
/* How long a turn is simulated: until each of its plays could have had so many samples (the first ten each are dealt evenly, common/sim.c), and as many again each time more is asked for.
   Whatever stops it, it goes on from the same sample later */
static const u8 simeaches[5] = {10, 20, 50, 100, 0};
#define SIMMAX 9999
u8 simper(void) { return simeaches[simeach]; }
static u16 rounds = 1;          /* the summary's: how many times so much */
static u8 armsof(u8 i) { const Best *b = best_of(i); u8 k; for (k = 0; k < b->n; k++) if (same_play(&b->p[k], &G.t[i].p)) return b->n; return b->n + 1; }
u16 simwant(u8 i) { u32 k = (u32)simper() * rounds * armsof(i); return !k || k > SIMMAX ? SIMMAX : (u16)k; }
u16 simhas(u8 i) { u8 was = you; u16 n; you = mover(i); n = kept_n(i); you = was; return n; }
/* the five best and the play made */
static u8 simming; static void simulate(void) { u16 k; u8 b = best; if (!sim.arms || sim.turn != at || sim.plies != plies) judge_load(at);
  if (sim.arms < 2 && sim.n) { show_turn(); v_msg("NOTHING MORE TO SIMULATE", 3); return; } k = sim.arms < 2 ? 1 : (u16)(simper() * sim.arms); simto = k ? (sim.n / k + 1) * k : 0; if (simto > SIMMAX) simto = SIMMAX;
  simming = 1; v_msg("SIMMING.", 1); v_side(); v_busy(1); v_hint(); simcut = 0; cutkeys = 1; k = 0; while (sim.n < (simto ? simto : SIMMAX) && sim_step()) { judge_save(); if (k == v_ticks()) continue; k = v_ticks(); v_sims(); } cutkeys = 0; simcut = 0; v_busy(0); simming = 0; judge_save();
  if (kin != kout) { k = kq[kout & 15]; if (k == K_ESC || k == K_ENTER || k == CTRL('M') || k == CTRL('P') || k == ' ') kout++; } stay = b; show_turn(); }
/* up or down the list as it stands */
static void listmove(s8 d) { u8 i, n = best_of(at)->n; order(); for (i = 0; best && i < n && ord[i] != best; i++) ; if (best) i++; if (d > 0 ? i < n : i > 0) { i += d; best = i ? ord[i - 1] : 0; } }
u8 is_simming(void) { return simming; }
static void review(u8 from) { u16 k; u8 n, o; at = from; side = P_MOVES; focus = F_NONE; phase = 3; show_turn();
  for (;;) { k = waitkey(); o = at; if (k == K68_RIGHT || k == CTRL('F')) { if (at + 1 < G.n) at++; } else if (k == K68_LEFT || k == CTRL('B')) { if (at) at--; } else if (k == C_HOME) at = 0; else if (k == C_END) at = G.n - 1; if (at != o) { show_turn(); continue; }
    if (k == K_ESC) { phase = 2; passed = 0; you = whom; return; }
    if (G.t[at].rank) { n = best_of(at)->n; o = best; if (k == K68_DOWN) listmove(1); else if (k == K68_UP) listmove(-1); else if (k >= ITEM && k <= (u16)ITEM + n) best = (u8)(k - ITEM); if (o != best) { show_play(); v_side(); } else if (k == K_ENTER || k == CTRL('M')) simulate(); else if (k == CTRL('E') && !G.t[at].bag) { v_msg("THE ENDGAME, DEEPER", 3); analyze(at, 1); show_turn(); } }
    else if (k == K_ENTER || k == CTRL('M') || k == CTRL('E')) { v_msg("ANALYZING", 3); analyze(at, 0); show_turn(); } } }
/* The summary waits for a key, and after a second of quiet goes on with the simulation of the turns, the one that has had least first, ten samples for each of its plays at a time. When every turn has had
   what the option says it stops, and CTRL+M gives them all as much again */
static u8 least(void) { u8 i, b = 255; u16 n, m = 0; for (i = 0; i < G.n; i++) if (ours(i) && G.t[i].rank && G.j[i].how != J_SOLVED && (n = simhas(i)) < simwant(i) && (b == 255 || n < m)) { b = i; m = n; } return b; }
/* the mistakes counted again: the same turn stays selected, wherever it stands now */
static void recount(void) { u8 t = msel ? sum.worst[msel - 1] : 255, i; tally(); msel = 0; if (t != 255) for (i = 0; i < sum.nworst; i++) if (sum.worst[i] == t) msel = i + 1; }
static u16 idle(void) { u8 i; u16 k, t, n; v_hint(); t = v_ticks(); for (;;) { if (kin != kout || m_waiting()) return waitkey(); if ((k = getkey(0)) != 0 && k != M_MOVE) { kq[kin & 15] = k; kshift[kin & 15] = shifted; kin++; return waitkey(); }      /* by way of waitkey, which knows CTRL+Q, F1 and the options */ if (passed) return waitkey(); if ((u16)(v_ticks() - t) < 60) continue; i = least(); if (i == 255) { passed = 1; v_msg("", 3); v_bar(); save_auto(); return waitkey(); }
    s_start(); s_str("SIMMING TURN "); s_num(i + 1, 0); v_msg(line, 3); n = simhas(i); k = 10 * armsof(i); goal = (n / k + 1) * k; if (goal > (k = simwant(i))) goal = k; v_busy(1); v_hint(); you = mover(i); judge_run(i); you = whom; v_busy(0); recount(); v_side(); if (kin != kout) { v_msg("", 3); return waitkey(); } if (simhas(i) == n) passed = 1; } }
/* a game that was ended before its end: both still have tiles */
static u8 early(void) { u8 i, a = 0, b = 0; for (i = 0; i < 27; i++) { a |= G.rack[0][i]; b |= G.rack[1][i]; } return a && b && G.zeros < 6 && G.n < MAXTURNS; }
/* the summary's menu: for the mouse */
static void sum_more(void) { if (!passed) return; if (rounds < 1000) rounds++; passed = 0; }
static void sum_menu(void) { u8 k; item[0] = "OPTIONS"; item[1] = "KEYS"; item[2] = "NEW GAME"; item[3] = "MORE ITERS"; k = menu("MENU", passed ? 4 : 3, 0); if (k == 0) options(); else if (k == 1) help(); else if (k == 2) THROW(NEW); else if (k == 3) sum_more(); v_side(); }
static void after(void) { u8 i, all = 1, d; u16 k; focus = F_NONE; histsel = 255; hl = 0; done = todo = 0; boxn = boxed = caret = 0; arrow = 0; you = whom = 0; passed = 0; rounds = 1; v_box(); rack_view(); for (i = 0; i < G.n; i++) if (ours(i)) { todo++; if (!G.t[i].rank) all = 0; } tally(); msel = 0; side = P_SUM; phase = 4;
  if (!early()) { v_side(); hintstale = 1; d = G.score[1] > G.score[0]; s_start(); if (G.score[0] == G.score[1]) s_str("A TIE."); else { s_name(d); s_str(d || WATCHED ? " WINS." : " WIN!"); } v_msg(line, G.score[0] >= G.score[1]);
    if (!all) do k = waitkey(); while (k != K_ENTER && k != ' ' && k != K_ESC && k != M_PRESS && !(k >= ITEM && k < LETTER)); }
  if (!all) { phase = 1; v_msg("ANALYZING", 3); v_side(); for (i = 0; i < G.n; i++) if (ours(i)) { if (!G.t[i].rank && !analyze(i, 0)) break; done++; tally(); v_side(); } save_auto(); }
  phase = 2; msel = 0; game_goto(G.n); v_msg("", 3); v_side();
  for (;;) { k = idle(); i = msel; if (k == K68_UP && msel) msel--; if (k == K68_DOWN && msel < sum.nworst) msel++; if (k >= ITEM && k <= (u16)ITEM + sum.nworst) { msel = (u8)(k - ITEM); k = K_ENTER; } if (i != msel && k != K_ENTER) v_side();
    if (k == K_TAB && WATCHED) { you = whom ^= 1; msel = 0; tally(); v_side(); } else if (k == CTRL('M') && passed) { sum_more(); v_side(); } else if (k == K68_F1 + 9) sum_menu();
    if (k == K_ENTER || k == ' ') { review(msel ? sum.worst[msel - 1] : 0); save_auto(); game_goto(G.n); recount(); side = P_SUM; highlight(0); rack_view(); v_side(); v_msg("", 3); } } }

/* ---- the title ---- */
static void picture(void) { static const u8 name[6] = {13, 1, 7, 16, 9, 5}; static Play p; u8 i; board_clear(); np = 0; arrow = 0; focus = F_NONE; for (i = 0; i < 16; i++) p.t[i] = 0; p.dir = ACROSS; p.sq = 0x73; p.len = p.n = 6; for (i = 0; i < 6; i++) p.t[i] = name[i]; hl = &p; for (i = 0; i < 7; i++) { slot[i] = 255; slotused[i] = 0; } sel = 255; boxn = boxed = caret = 0; }
/* the words are read in from the disk; other disks may be asked for. 0: not to be had. last: there are no others in memory */
static u8 words_in(u8 l, u8 last) { u8 s; static char t[24]; for (;;) { side = P_LOAD; loaded = 0; v_all(); v_msg("READING THE WORDS", 3); if (lex_there(l) && lex_load(l)) { v_msg("", 3); mn = 0; side = P_TITLE; return 1; }
    s = 0; { const char *q = !lex_there(l) ? "INSERT DISK " : lexbad == LEX_ROOM ? "NO MEMORY FOR " : "CANNOT READ "; while (*q) t[s++] = *q++; q = lexname[l]; while (*q) t[s++] = *q++; t[s] = 0; } item[0] = "TRY AGAIN"; item[1] = last ? "QUIT" : "CANCEL"; side = P_MENU; v_msg("", 3); s = menu(t, 2, 0); if (last ? s == 1 : s) { side = P_TITLE; return 0; } } }
/* the rated players' numbers, if this choice of players needs them; without them the title says FULL POWER again, and why. need: is anybody rated */
static u8 rated(u8 need) { u8 k; if (!need || rated_ready()) return 1; v_msg("READING THE RATED PLAYERS", 3); k = rated_load(); if (k != 1) { v_msg(k ? "RATED PLAYERS NEED MORE MEMORY" : "RATED PLAYERS ARE ON ANOTHER DISK", 2); level = level2 = 0; return 0; } v_msg("", 3); return 1; }
static const char *side_level(u8 p, u8 l) { static char b[2][24]; const char *a = p ? "MAGPIE 2: " : "MAGPIE 1: "; u8 n = 0; while (*a) b[p][n++] = *a++; a = levels[l]; while ((b[p][n++] = *a++) != 0) ; return b[p]; }
/* the last game can go on with its own lexicon only; it waits in memory while the title is set to the other */
static u8 lastgame(void) { return havegame && gamelex == lex; }
/* 1 to go on with the game there is, 0 for a new one. After a game NEW GAME is what is wanted */
static u8 title(void) { static u8 again; u8 k, n; ingame = 0; phase = 0; giveup = standing = 0; stand_for = 0; you = 0; picture(); side = P_TITLE; msel = again && lastgame(); again = 1; mtitle = "MAGPIE"; mn = 0; v_msg("", 3); v_all();
#define LINE(i, s) { mid[n] = i; item[n++] = s; }
  for (;;) { n = 0; if (lastgame()) LINE(8, "LAST GAME") LINE(0, "NEW GAME") LINE(9, watch ? "MAGPIE VS MAGPIE" : "YOU VS MAGPIE") if (watch) { LINE(1, side_level(0, level)) LINE(10, side_level(1, level2)) LINE(11, paces[pace]) } else { LINE(1, levels[level]) LINE(2, firsts[first]) } LINE(3, cnames[clk]) LINE(4, lexname[lex]) LINE(5, "OPTIONS") LINE(6, "KEYS") LINE(7, "QUIT")
    k = menu("MAGPIE", n, msel); if (k == 255) continue; k = mid[k]; n = msel; if (k == 8 || k == 0) { if (!(k && G.over) && !rated(level | ((k ? WATCHED : watch) ? level2 : 0))) continue; hl = 0; return k == 8; }
    if (k == 9) { watch ^= 1; if (watch) rated(level2); } else if (k == 1) { k = level == 4 ? 0 : level + 1; if (rated(k)) level = k; } else if (k == 10) { k = level2 == 4 ? 0 : level2 + 1; if (rated(k)) level2 = k; } else if (k == 11) pace = (pace + 1) & 3; else if (k == 2) first = first == 2 ? 0 : first + 1; else if (k == 3) clk = (clk + 1) & 3;
    else if (k == 4) { u8 was = lex, o = lastgame(); modal++; if (o && savedn != G.n && !m_hard()) insist(put_away, "GO ON UNSAVED");      /* while its disk is still in the drive */
      if (!words_in(1 - lex, 0) && !words_ok && !words_in(was, 1)) THROW(QUIT); modal--; rated(level | (watch ? level2 : 0)); picture(); mn = 0; v_all(); msel = n - o + lastgame(); } else if (k == 5) { options(); msel = n; } else if (k == 6) { help(); msel = n; } else if (k == 7) THROW(QUIT); } }
static void __attribute__((noinline)) game(void) { u8 r; for (;;) { if (why_ == QUIT) return; if (title()) { game_goto(G.n); if (G.n) lastplay = G.t[G.n - 1].p; else no_tiles(PASS); }
    else { u16 s = (u16)(m_time() * 40503u >> 4); lastplay.dir = PASS; savedn = 255; game_new(s, watch || !first ? (u8)(s >> 7 & 1) : first - 1); you = 1; judge_clear(); you = 0; judge_clear(); WATCHED = watch; G.timed = minutes[clk]; G.left[0] = G.left[1] = (s16)G.timed * 60; G.frac[0] = G.frac[1] = 0; }
    you = WATCHED && !G.over ? G.turn : 0; hold = whom = 0; ingame = 1; havegame = 1; gamelex = lex; nosave = 0; phase = 0; sim.arms = 0; before = lit = v_ticks(); cur = 0x77; down = 0; side = P_HIST; focus = F_NONE; histsel = 255; boxn = boxed = caret = 0; hl = G.over ? 0 : &lastplay; rack_view(); v_all();
    while (!G.over) { save_auto(); game_ready(); focus = F_NONE; before = v_ticks(); running = G.timed != 0; v_side(); if (!WATCHED && G.turn == 0) { r = person(); clock_run(); running = 0; if (r == 2) break; lastplay = pv; focus = F_NONE; np = 0; boxn = boxed = caret = 0; arrow = 0; sel = 255; v_box(); game_commit(&lastplay); }
      else { magpie(); if (giveup) break; lastplay = G.t[G.n - 1].p; } if (G.over && G.timed) overtime(); histsel = 255; if (WATCHED) you = G.turn; highlight(&lastplay); rack_view(); lit = v_ticks(); }
    running = 0; if (giveup) { giveup = 0; game_goto(G.n); } G.over = 1; save_auto(); after(); } }
static u8 put_settings(void) { u8 r; v_msg("SAVING", 3); r = set_write(0); return r; }
/* runs until the person has had enough. l: the lexicon to begin with */
void desk(u8 l) { you = 0; ingame = 0; picture(); if (!lex_there(l) && lex_there(1 - l)) l = 1 - l; if (!words_in(l, 0) && !words_in(1 - l, 0)) return; set_write(1); picture(); why_ = 0; under = 0; CATCH(); modal = 0; running = 0; thinking = canstop = simming = 0; cutkeys = simcut = 0; asking = 0; drag = 0; kin = kout = 0; blanks = nerf = 0; if (why_ == QUIT) { t_str("quit"); t_nl(); modal = 1; insist(havegame && (gamelex == lex || m_hard()) ? put_away : put_settings, "QUIT UNSAVED"); return; } game(); }
