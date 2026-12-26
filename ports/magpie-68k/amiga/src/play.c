/* The game: what keys and mouse do. The rules of move entry are MAGPIEdx's (gui/src/entry.rs), as DESKTOP.md puts them; the turns, the clocks and the review follow common/app.c. */
#include "play.h"
#include "tables.h"
#include "low.h"
/* what app.h and the referee know by these names */
u8 nolabels, light, nopoints, vowels, clk, hz = 50, kind, cur = 0x77, down, focus, slot[7], slotused[7], sel, side, phase, mn, msel, you, level, first, at, best, done, todo, inopt, hidden, plies = 2; const char *mitem[MITEMS], *mtitle; const Play *hl; Play shownplay; Summary sum;
const char *const gradename[5] = {"BEST", "GOOD", "INACCURACY", "MISTAKE", "BLUNDER"};
u8 arrow, held = 255, boxn, npend, psq[7], ptile[7], pslot[7], pvr, pvok, evi, evto, page, simming, lex = 2, have[2], upper = 1, lace, planes = 2, prog, probad; char box[32]; Play pv; u32 loaded, toload;
u8 watch, lev1, pace, halt, whom;
u8 dragsq = 255, dragcaret = 255, dragslot = 255;
const char *const lexname[2] = {"NWL23", "CSW24"};
static u8 leave;                /* 1 the program ends, 2 back to the title, 3 this game is over as it stands and is reviewed */
static u32 lit;                         /* when the last play was made */
static u8 savedkind, canload;           /* what lies in fp: 1 a game that goes on, 2 one that is over */
static u8 infile;                       /* G is that game too, as it went on */
static u8 lastin, lastlex, lastplies, lastlevel;       /* the last game is over and still in G, for fp keeps another that goes on */
static Best *bests; Best *best_of(u8 t) { return bests + t; } void best_keep(u8 t) { (void)t; }
static Kept *kepts; void v_keep(void) { } /* the consoles' battery save */ void v_kept(Kept *k, u8 i, u8 save) { if (save) kepts[i] = *k; else *k = kepts[i]; }
u8 mover(u8 n) { return (u8)(G.turn ^ ((G.n - n) & 1)); }
static u8 shower(void) { return WATCHED ? G.turn : you; }      /* whose rack is seen */
const char *who_is(u8 p) { static const char *const n[2] = {"MAGPIE 1", "MAGPIE 2"}; return WATCHED ? n[p] : p == you ? "YOU" : "MAGPIE"; }
static char *add(char *b, const char *s) { while (*s) *b++ = *s++; *b = 0; return b; }
u8 sq_of(u8 i) { u8 r = 0; while (i >= 15) { i -= 15; r += 16; } return r | i; }
/* ---- what the square shows ---- */
static u8 inplay(const Play *p, u8 i) { u8 k; if (p->dir > DOWN) return 0; if (p->dir) { if (((i ^ p->sq) & 15) || i < p->sq) return 0; k = (u8)(i - p->sq) >> 4; } else { if (((i ^ p->sq) & 0xF0) || i < p->sq) return 0; k = i - p->sq; } return k < p->len ? p->t[k] : 0; }
u8 look(u8 i) { u8 t = let[0][i], k; if (hl && (k = inplay(hl, i)) != 0) { kind = Q_LAST; return k; } if (t) { kind = Q_TILE; return t; } for (k = 0; k < npend; k++) if (psq[k] == i) { kind = Q_PEND; return ptile[k]; } kind = Q_EMPTY; return 0; }
u8 unseen(u8 *c) { static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; u8 i, n = 0, t; for (i = 0; i < 27; i++) c[i] = dist[i] - G.rack[shower()][i]; for (i = 0; i < 240; i++) if ((t = let[0][i]) != 0) c[t & BLANK ? 0 : t]--; for (i = 0; i < 27; i++) n += c[i]; return n; }
/* ---- time ---- */
static u32 skew; u16 v_ticks(void) { return (u16)(m_frames + skew); }          /* the engine's clock: put forward, its longer searches end */
static u16 before; static u8 running;
static void clock_run(void) { u16 n = (u16)m_frames, d = n - before; u8 p = G.turn, c = 0; before = n; if (!running) return; d += G.frac[p]; while (d >= hz) { d -= hz; G.left[p]--; c = 1; } G.frac[p] = (u8)d; if (c) ui_clocks(); }
static const u8 minutes[4] = {0, 5, 10, 25};
/* ten points for each minute over, or part of one */
static void overtime(void) { u8 p; s16 l, pen; for (p = 0; p < 2; p++) { l = G.left[p]; pen = 0; while (l < 0) { l += 60; pen += 10; } G.score[p] -= pen; G.last[p] -= pen; } }
/* ---- events: a few are kept while the engine works ---- */
#define NQ 16
static Event q[NQ]; static u8 qa, qn; static s16 mx, my; static u8 moved;
static void pump(void) { Event e; while (m_event(&e)) { mx = e.x; my = e.y; if (e.type == E_MOVE) { moved = 1; continue; } if (qn < NQ) q[(qa + qn++) % NQ] = e; } }
static u8 waiting(u16 ch) { u8 i; for (i = 0; i < qn; i++) { Event *e = &q[(qa + i) % NQ]; if (e->type == E_KEY && e->ch == ch) return 1; if (ch == 27 && e->type == E_DOWN && grid_hit(e->x, e->y) == 27) return 1; } return 0; }
static void drop_events(void) { pump(); qn = 0; moved = 0; }
#define B_NONE 0
#define B_PLAY 1                /* one search: it may be cut once it has a play */
#define B_DEEP 2                /* an endgame or one tile in the bag: they look at the clock themselves */
#define B_SIM 3                 /* any event stops it */
#define B_LOOK 4                /* Esc does */
static u8 busy; static u16 since, budget; volatile u8 hurried; volatile u16 took;    /* frames */ u8 judging; static u16 shownn; static u8 shownsec;
static u8 heard;        /* watching: that a key or click waits until the play is found has been said */
static void saysec(void) { u16 s = (u16)((u16)m_frames - since) / hz; if ((u8)s != shownsec || (WATCHED && qn && !heard)) { char *b = msgbuf; shownsec = (u8)s; heard = qn != 0; if (WATCHED && qn) b = add(b, "ONE MOMENT. "); b = add(add(b, who_is(G.turn)), " IS THINKING, "); num(b, s); while (*b) b++; *b++ = ' '; *b++ = 'S'; *b = 0; say(msgbuf, 3); ui_msg(); grid_show(); } }
void think_tick(void) { static u16 last; u16 t = (u16)m_frames; if (t == last) return; last = t; pump();
  if (busy == B_PLAY || busy == B_DEEP) { u16 el = t - since; clock_run(); if (!hurried && ((!WATCHED && waiting(27)) || (G.timed && (el > budget || G.left[G.turn] <= 2)))) { hurried = 1; if (busy == B_DEEP) skew += 30000; } if (hurried && busy == B_PLAY && ntop && top[0].dir <= DOWN) simcut = 1; if (el > 3 * hz || (WATCHED && qn)) saysec(); }
  else if (busy == B_SIM) { if (qn) simcut = 1; if (judging && sim.n != shownn && (sim.n & 1)) { char *b = add(msgbuf, "SIMMING TURN "); shownn = sim.n; num(b, judging); while (*b) b++; b = add(b, ", "); num(b, sim.n); while (*b) b++; add(b, " ITERS"); say(msgbuf, 3); ui_msg(); ui_part(); grid_show(); } }
  else if (busy == B_LOOK && waiting(27)) simcut = 1; }
/* ---- the mouse: a click counts where the button went down and up; five pixels further it is a drag ---- */
static u8 can_drag; static u8 btn, dragging, psrc = 255; static s16 px, py; static u16 phot; static u8 pat_;
static u8 hit(void) { return d_hit(mx, my); }
static u8 pend_at(u8 s) { u8 k; for (k = 0; k < npend; k++) if (psq[k] == s) return k; return 255; }
static u8 open_at(u8 i) { u8 s = sq_of(i); return !let[0][s] && pend_at(s) == 255; }
static void drag_end(void) { dragging = 0; dragsq = dragcaret = dragslot = 255; m_ghost(0, 0, 0); }
/* where a rack tile goes: past each tile whose gap with the next the pointer has crossed. The place it goes before, or 255 where it is */
static u8 gap_at(u8 from) { u8 i, s = from; for (i = from + 1; i < 7; i++) if (mx > (s16)(lay->rx + i * lay->rp - (lay->rp - lay->rw) / 2)) s = i + 1; for (i = from; i--; ) if (mx < (s16)(lay->rx + (i + 1) * lay->rp - (lay->rp - lay->rw) / 2)) s = i; return s == from ? 255 : s; }
static u8 on_rack(void) { return my >= (s16)lay->ry - 2 && mx < (s16)(lay->rx + 7 * lay->rp + 8); }
static void drag_to(void) { u8 h = hit(), a = dragsq, b = dragcaret, c = dragslot; dragsq = dragcaret = 255; if (h < 225) { if (open_at(h)) dragsq = h; } else if (on_rack()) { if (psrc >= 225) dragcaret = gap_at(psrc - 225); else dragslot = pslot[pend_at(sq_of(psrc))]; } if (h < 225 && psrc < 225) dragslot = 255; if (a != dragsq || b != dragcaret || c != dragslot) ui(U_BOARD | U_RACK); }
static u8 drag_off(void);
static u16 mouse_down(Event *e) { if (e->b) { drag_off(); return K68_F1 + 9; } btn = 1; px = e->x; py = e->y; phot = grid_hit(px, py); pat_ = hit(); psrc = 255; if (can_drag && ((pat_ >= 225 && pat_ < 232 && slot[pat_ - 225] != 255 && !slotused[pat_ - 225]) || (pat_ < 225 && pend_at(sq_of(pat_)) != 255))) psrc = pat_; return 0; }
static void mouse_move(void) { s16 dx = mx - px, dy = my - py; if (!btn || psrc == 255) return; if (dx < 0) dx = -dx; if (dy < 0) dy = -dy; if (!lace) dy += dy; if (!dragging) { u8 t; if (dx + dy < 5) return; dragging = 1; t = psrc >= 225 ? slot[psrc - 225] : ptile[pend_at(sq_of(psrc))]; if (psrc >= 225) dragslot = psrc - 225; m_ghost(f_ghost + (t & 31) * 7, 5, 7); ui(U_BOARD | U_RACK); } drag_to(); }
static u16 mouse_up(void) { u8 h; if (!btn) return 0; btn = 0; if (dragging) { mouse_move(); evi = psrc; evto = dragsq != 255 ? dragsq : dragcaret != 255 ? 240 + dragcaret : psrc < 225 && on_rack() && hit() >= 225 ? 225 : 255; drag_end(); ui(U_BOARD | U_RACK); psrc = 255; return evto == 255 ? 0 : EV_DROP; }
  psrc = 255; if (phot) return grid_hit(mx, my) == phot ? phot : 0; h = hit(); if (h != pat_ || h == 255) return 0; evi = h; return h < 225 ? EV_SQ : EV_RACK; }
/* any key ends a drag, and so does the other button: the tiles may lie elsewhere after it */
static u8 drag_off(void) { u8 was = dragging; if (was) { drag_end(); btn = 0; ui(U_BOARD | U_RACK); } psrc = 255; return was; }
static u16 nextev(void) { Event e; u16 k = 0; pump(); if (moved && !qn) { moved = 0; mouse_move(); } if (!qn) return 0; e = q[qa]; qa = (qa + 1) % NQ; qn--; { s16 x = mx, y = my; mx = e.x; my = e.y; if (e.type == E_KEY) { if (!(drag_off() && e.ch == 27)) k = e.ch; } else if (e.type == E_DOWN) k = mouse_down(&e); else if (e.type == E_UP && !e.b) k = mouse_up(); if (qn) { mx = x; my = y; } } return k; }
/* ---- the next key or click that means something; those that mean the same everywhere are dealt with here. 0 when leave says so ---- */
static u8 sure(const char *t); static void newgame(void); static u8 menu(const char *title, u8 n, u8 start); static void options(void); static void draw_name(void); static u8 save(void); static void keypages(void); static void ask_quit(void); static u8 depth;
static u16 common(u16 k) { u8 h = k == K68_F1 || k == K68_HELP || k == ('/' | MC), c = can_drag; if (depth) { if (!h || (side != P_MENU && side != P_TITLE)) return k; keypages(); ui(U_ALL); return 0; } depth = 1; if (h) keypages(); else if (k == ('Q' | MC)) ask_quit(); else if (k == (',' | MC)) options(); else if (k == ('S' | MC)) { if (side != P_TITLE) save(); } else if (k == ('N' | MC)) { if (side == P_TITLE) ; else if (!G.over) newgame(); else if (sure("NEW GAME?")) leave = 2; } else { depth = 0; return k; } depth = 0; can_drag = c; /* a menu had put it out */ ui(U_ALL); return 0; }
volatile u8 idles;      /* for the referee: everything has been answered */
static u16 waitev(void) { u16 k; ui(U_ALL); for (;;) { if (leave) return 0; k = nextev(); if (k && (k = common(k)) != 0) return k; if (!k) { clock_run(); if (!qn) { idles++; m_vsync(); } } } }
static void show(u8 p) { side = p; }
static u8 menu(const char *title, u8 n, u8 start) { u16 k; u8 i, d = depth, was = side, on = mn, om = msel; const char *ot = mtitle; mtitle = title; mn = n; msel = start; side = was == P_TITLE ? P_TITLE : P_MENU; can_drag = 0; depth = side == P_TITLE ? d : 1;
  for (;;) { k = waitev(); if (!k) { i = 255; break; } k &= ~MS; if (k == K68_UP) msel = msel ? msel - 1 : n - 1; else if (k == K68_DOWN) msel = msel + 1 < n ? msel + 1 : 0; else if (k == 13 || k == ' ' || k == (13 | MC)) { i = msel; break; } else if (k == 27 || (k == K68_F1 + 9 && was != P_TITLE)) { i = 255; break; } else if (k >= EV_ITEM && k < EV_ITEM + n) { i = k - EV_ITEM; msel = i; break; }
    else if (k >= 'A' && k <= 'Z') { u8 j; for (j = 1; j <= n; j++) { u8 z = (msel + j) % n; if (mitem[z][0] == k) { msel = z; break; } } if (n == 2 && j <= n) { i = msel; break; } } }
  depth = d; side = was; mtitle = ot; mn = on; msel = om; return i; }
static u8 sure(const char *t) { const char *a = mitem[0], *b = mitem[1]; u8 r; mitem[0] = "NO"; mitem[1] = "YES"; r = menu(t, 2, 0) == 1; mitem[0] = a; mitem[1] = b; return r; }
/* the game that goes on is to be given up: a new one, the review of what there is, or no */
static void newgame(void) { const char *o[3]; u8 i, r; if (!G.n) { leave = 2; return; } for (i = 0; i < 3; i++) o[i] = mitem[i]; mitem[0] = "YES, NEW GAME"; mitem[1] = "REVIEW GAME"; mitem[2] = "CONTINUE GAME"; r = menu("NEW GAME?", 3, 0); for (i = 0; i < 3; i++) mitem[i] = o[i]; if (r < 2) leave = r + 2; }
static void keypages(void) { u8 was = side; u16 k; side = P_KEYS; page = 0; for (;;) { k = waitev(); if (!k || k == 27) break; if (page == 2) break; page++; } side = was; }
static void ask_quit(void) { const char *o[3]; u8 i, r, dirty = G.n && !G.over && side != P_TITLE; for (i = 0; i < 3; i++) o[i] = mitem[i]; mitem[0] = "NO"; mitem[1] = dirty ? "SAVE AND QUIT" : "YES"; mitem[2] = "QUIT WITHOUT SAVING"; r = menu("QUIT MAGPIE?", dirty ? 3 : 2, 0); for (i = 0; i < 3; i++) mitem[i] = o[i]; if (r == 1 && dirty && !save()) return; if (r == 1 || r == 2) leave = 1; }
/* ---- saved game and settings: one file each, in the program's drawer ---- */
#define MAGIC 0x4D475031UL
typedef struct { u32 magic, size; u8 lex, plies, spare[2]; Game g; } File; static struct { u32 magic, size; u8 lex, plies, spare[2]; } head; static File *fp; static struct { u32 magic; u8 o[16]; } sets;
/* what need not lie in the program: it goes where the tables have left room */
u8 play_room(void) { if (!fp) fp = m_alloc(sizeof(File), 0); if (!bests) bests = m_alloc(MAXTURNS * sizeof(Best), 0); if (!kepts) kepts = m_alloc(MAXTURNS * sizeof(Kept), 0); return fp && bests && kepts; }
#define NOPT 16               /* the last four were 0 before they meant anything: what 0 says is as it was */
static u8 *const opt[NOPT] = {&nolabels, &light, &nopoints, &vowels, &clk, &plies, &level, &first, &upper, &lace, &planes, &lex, &d_styled, &watch, &lev1, &pace}; static const u8 optmax[NOPT] = {1, 1, 1, 1, 3, 4, 4, 2, 1, 1, 4, 1, 1, 1, 4, 3};
/* fp has the game that can be gone on with: G goes there when it is on the disk, or over */
static void to_file(void) { fp->lex = lex; fp->plies = plies; fp->spare[0] = level; fp->g = G; savedkind = G.over ? 2 : 1; lastin = 0; }
static u8 save(void) { s32 n; if (!G.n && !G.nbag) return 0; if (!need_home()) { say("NOT SAVED", 2); return 0; } say("SAVING", 3); ui(U_PANEL); head.magic = MAGIC; head.size = sizeof(File); head.lex = lex; head.plies = plies; head.spare[0] = level; m_quiet(1); n = m_save2("MAGPIE.game", &head, sizeof head, &G, sizeof(Game)); if (n != sizeof(File)) { say("CANNOT SAVE: IS THE DISK PROTECTED?", 2); return 0; }
  to_file(); infile = 1; say("GAME SAVED", 1); return 1; }
static u8 load(void) { m_quiet(1); if (m_size("MAGPIE.game") != sizeof(File) || m_load("MAGPIE.game", fp, sizeof(File)) != sizeof(File) || fp->magic != MAGIC || fp->size != sizeof(File) || fp->lex > 1 || fp->g.n > MAXTURNS || fp->g.nbag > 100 || fp->g.turn > 1 || fp->plies > 4) return 0; if (fp->g.j[0].spare > 5) fp->g.j[0].spare = 0; return fp->g.over ? 2 : 1; }
static u8 save_sets(void) { u8 i; sets.magic = MAGIC; for (i = 0; i < NOPT; i++) sets.o[i] = *opt[i]; if (!need_home()) { say("NOT SAVED", 2); return 0; } m_quiet(1); say("SAVING", 3); ui(U_PANEL); if (m_save("MAGPIE.prefs", &sets, sizeof sets) != sizeof sets) { say("CANNOT SAVE: IS THE DISK PROTECTED?", 2); return 0; } say("OPTIONS SAVED", 1); return 1; }
static void load_sets(void) { u8 i; if (m_load("MAGPIE.prefs", &sets, sizeof sets) != sizeof sets || sets.magic != MAGIC) return; for (i = 0; i < NOPT; i++) if (sets.o[i] <= optmax[i]) *opt[i] = sets.o[i]; if (!plies) plies = 2; if (planes != 4) planes = 2; }
/* ---- the rack in order: letters, blanks, gaps, or vowels before the rest. Tiles laid on the board stay laid ---- */
static u8 place_of(u8 t) { if (t == 255) return 99; if (!t) return 98; return vowels && !(t == 1 || t == 5 || t == 9 || t == 15 || t == 21) ? t + 32 : t; }
static void swap_slots(u8 i, u8 j) { u8 t, k; t = slot[i]; slot[i] = slot[j]; slot[j] = t; t = slotused[i]; slotused[i] = slotused[j]; slotused[j] = t; for (k = 0; k < npend; k++) if (pslot[k] == i) pslot[k] = j; else if (pslot[k] == j) pslot[k] = i; if (held == i) held = j; else if (held == j) held = i; }
static void arrange(void) { u8 i, j; for (i = 1; i < 7; i++) for (j = i; j && place_of(slot[j - 1]) > place_of(slot[j]); j--) swap_slots(j, j - 1); }
static void rack_show(const u8 *r) { u8 i, j, n = 0; for (i = 1; i < 28; i++) { u8 t = i == 27 ? 0 : i; for (j = 0; j < r[t]; j++) slot[n++] = t; } while (n < 7) slot[n++] = 255; for (i = 0; i < 7; i++) slotused[i] = 0; held = 255; arrange(); }
static void shuffle(void) { u8 i, j; for (i = 6; i; i--) { j = (u8)((u16)m_frames * 7 + i * 3) % (i + 1); if (i != j) swap_slots(i, j); } }
static void move_slot(u8 from, u8 to) { while (from + 1 < to) { swap_slots(from, from + 1); from++; } while (from > to) { swap_slots(from, from - 1); from--; } }
/* ---- a play put down ---- */
static u8 oneline(void) { return pvr == OK || pvr == E_WORD; }
static void preview(void) { pvr = E_LINE; pvok = 0; if (!npend) { say("", 0); return; } pvr = check_play(psq, ptile, npend, &pv); pvok = oneline(); if (pvok) say("", 0); else if (pvr == E_LINE) say("NOT IN ONE LINE", 3); else if (pvr == E_GAP) say("THERE IS A GAP", 3); else say(onboard ? "MUST TOUCH A TILE" : "MUST COVER THE CENTER", 3); }
static void take_all(void) { u8 i; npend = 0; for (i = 0; i < 7; i++) slotused[i] = 0; pvok = 0; }
static void take_k(u8 k) { slotused[pslot[k]] = 0; npend--; for (; k < npend; k++) { psq[k] = psq[k + 1]; ptile[k] = ptile[k + 1]; pslot[k] = pslot[k + 1]; } }
static void clear_all(void) { take_all(); held = 255; arrow = 0; boxn = 0; box[0] = 0; say("", 0); }
static void put_tile(u8 s, u8 tile, u8 from) { if (npend == 7 || slotused[from] || let[0][s] || pend_at(s) != 255) return; psq[npend] = s; ptile[npend] = tile; pslot[npend++] = from; slotused[from] = 1; if (held == from) held = 255; }
static u8 slot_of(u8 t) { u8 i; for (i = 0; i < 7; i++) if (slot[i] == t && !slotused[i]) return i; return 255; }
static u8 isopen(u8 s) { return !let[0][s] && pend_at(s) == 255; }
/* the arrow to the next open square, over tiles. Past the edge it goes away, or stays (skipping, and going back) */
static void step(u8 back, u8 stay) { u8 s = cur; for (;;) { if (back) { if (down ? s < 16 : !(s & 15)) return; s -= down ? 16 : 1; } else { if (down ? s >= 224 : (s & 15) == 14) { if (!stay) arrow = 0; return; } s += down ? 16 : 1; } if (isopen(s)) { cur = s; return; } } }
static u8 ask_letter(void) { u16 k; u8 was = side, d = depth, c = 0; depth = 1; can_drag = 0; side = P_PICK; say("TYPE OR CLICK ITS LETTER", 1); for (;;) { k = waitev() & ~MS; if (!k || k == 27) break; if (k >= 'A' && k <= 'Z') { c = k - '@'; break; } if (k > EV_LETTER && k < EV_LETTER + 27) { c = k - EV_LETTER; break; } } depth = d; side = was; return c; }
static void lay_blank(u8 s) { u8 i = slot_of(0), c; if (i == 255) return; c = ask_letter(); if (c) { u8 here = arrow && cur == s; put_tile(s, c | BLANK, i); if (here) step(0, 0); } held = 255; }
static void type_letter(u8 c, u8 shift) { u8 i = 255, t = c; if (shift && (i = slot_of(0)) != 255) t = c | BLANK; if (i == 255) i = slot_of(c); if (i == 255 && (i = slot_of(0)) != 255) t = c | BLANK; if (i == 255 || !isopen(cur)) return; put_tile(cur, t, i); step(0, 0); preview(); }
static void click_square(u8 i) { u8 s = sq_of(i), k = pend_at(s); if (k != 255) { boxn = 0; take_k(k); preview(); return; } if (let[0][s]) return; boxn = 0;
  if (held != 255) { u8 h = held; held = 255; if (!slot[h]) { lay_blank(s); } else put_tile(s, slot[h], h); preview(); return; }
  if (arrow && cur == s) { if (!down) down = 1; else { arrow = 0; down = 0; } } else { if (!arrow) down = 0; arrow = 1; cur = s; } }
static void drop_tile(void) { u8 k, s; boxn = 0; if (evi >= 225) { u8 f = evi - 225; if (evto >= 240) { move_slot(f, evto - 240); return; } if (evto < 225) { s = sq_of(evto); held = 255; if (!slot[f]) lay_blank(s); else put_tile(s, slot[f], f); preview(); } return; }
  k = pend_at(sq_of(evi)); if (k == 255) return; if (evto < 225) psq[k] = sq_of(evto); else take_k(k); preview(); }
/* ---- the move box: 8D RETAINS, D8 RETAINS, ex ABC, pass. What can be read of it is put down on the board ---- */
#define BX_NONE 0
#define BX_PLAY 1
#define BX_EX 2
#define BX_PASS 3
static u8 boxkind, exmark[7]; static const char *boxwhy;
static u8 up(char c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
static u8 isalpha_(char c) { c = up(c); return c >= 'A' && c <= 'Z'; }
static u8 word_is(const char *a, const char *w) { u8 i; for (i = 0; w[i]; i++) if (up(a[i]) != w[i]) return 0; return a[i] == 0 || a[i] == ' '; }
/* a coordinate: its square, and across or down in *d; 255 if it is none */
static u8 coord(const char *a, u8 *d) { u8 r = 0, c, i = 0; if (isalpha_(a[0])) { c = up(a[0]) - 'A'; i = 1; *d = 1; } else { c = 99; *d = 0; } while (a[i] >= '0' && a[i] <= '9' && r < 16) r = r * 10 + a[i++] - '0'; if (!r || r > 15) return 255; if (c == 99) { if (!isalpha_(a[i])) return 255; c = up(a[i++]) - 'A'; } if (c > 14 || (a[i] && a[i] != ' ')) return 255; return (r - 1) << 4 | c; }
static void read_box(void) { const char *a = box, *b, *w; u8 s, d, lo = 0, hi = 0, i, n = 0; take_all(); boxkind = BX_NONE; boxwhy = "TYPE 8D WORD, ex AB OR pass"; for (i = 0; i < 7; i++) exmark[i] = 0; while (*a == ' ') a++; for (b = a; *b && *b != ' '; b++) ; while (*b == ' ') b++;
  if (word_is(a, "PASS") && !*b) { boxkind = BX_PASS; return; }
  if (word_is(a, "EX") || word_is(a, "EXCH") || word_is(a, "EXCHANGE")) { for (w = b; *w; w++) { u8 t; if (*w == ' ') continue; if (*w == '?') t = 0; else if (isalpha_(*w)) t = up(*w) - '@'; else { boxwhy = "LETTERS TO EXCHANGE, PLEASE"; return; } i = slot_of(t); if (i == 255) { boxwhy = "THAT TILE IS NOT ON YOUR RACK"; return; } slotused[i] = 1; exmark[i] = 1; n++; } if (n) boxkind = BX_EX; else boxwhy = "WHICH TILES? ex ABC"; for (i = 0; i < 7; i++) slotused[i] = 0; return; }
  s = coord(a, &d); w = b; if (s == 255) { if (*b && (s = coord(b, &d)) != 255) w = a; else { if (*a) boxwhy = "WHERE? 8D WORD, OR D8 WORD DOWN"; return; } } if (!*w || *w == ' ') { boxwhy = "WHICH WORD?"; return; }
  for (b = w; *b && *b != ' '; b++) { if (*b >= 'a' && *b <= 'z') lo = 1; if (*b >= 'A' && *b <= 'Z') hi = 1; }
  for (b = w; *b && *b != ' '; b++) { u8 t = up(*b) - '@', f; if (*b == '(' || *b == ')') continue; if (n || s == 0xFF) { if (d ? s >= 224 : (s & 15) == 14) { boxwhy = "IT RUNS OFF THE BOARD"; return; } s += d ? 16 : 1; } n = 1; 
    if (let[0][s]) { if (*b != '.' && (!isalpha_(*b) || (let[0][s] & 31) != t)) { boxwhy = "THE BOARD HAS ANOTHER TILE THERE"; return; } continue; } if (!isalpha_(*b)) { boxwhy = "THAT IS NOT A WORD"; return; }
    if (lo && hi && *b >= 'a') { f = slot_of(0); t |= BLANK; } else { f = slot_of(t); if (f == 255) { f = slot_of(0); t |= BLANK; } } if (f == 255) { boxwhy = "YOUR RACK LACKS A TILE FOR IT"; return; } put_tile(s, t, f); }
  if (!npend) { boxwhy = "THAT IS ON THE BOARD ALREADY"; return; } preview(); boxkind = BX_PLAY; }
static void box_key(u16 k) { if (k == 8) { if (boxn) box[--boxn] = 0; } else if (boxn < 30) { char c = (char)k; if (k >= ('A' | MS) && k <= ('Z' | MS)) c = (char)(k & 127); else if (c >= 'A' && c <= 'Z') c += 32; box[boxn++] = c; box[boxn] = 0; } say("", 0); read_box(); if (!boxn) { take_all(); say("", 0); } }
/* ---- the person's turn. 1: the play is in pv; 0: leave ---- */
static void blankplay(u8 dir) { u8 i; for (i = 0; i < 16; i++) pv.t[i] = 0; pv.dir = dir; pv.sq = pv.len = pv.n = 0; pv.score = pv.eq = 0; }
static u8 exchange(const u8 *mark) { u8 i, n = 0; blankplay(EXCHANGE); for (i = 0; i < 7; i++) if (mark[i]) pv.t[n++] = slot[i]; if (!n) return 0; pv.len = pv.n = n; pv.eq = leave_after(&pv); return 1; }
static u8 enter(void) { u8 i; char *b; if (boxn) { read_box(); if (boxkind == BX_PASS) { clear_all(); blankplay(PASS); return 1; } if (boxkind == BX_EX) { if (G.nbag < 7) { say("TOO FEW TILES IN THE BAG", 2); return 0; } take_all(); return exchange(exmark); } if (boxkind == BX_NONE) { say(boxwhy, 2); return 0; } }
  if (!npend) { say("NO TILES ARE DOWN YET", 3); return 0; } preview(); if (pvr == OK) return 1; if (pvr != E_WORD) return 0; if (pv.len < 2) { say("ONE TILE IS NOT A WORD", 2); return 0; } for (b = msgbuf, i = 0; i < 16 && badword[i]; i++) *b++ = '@' + badword[i]; { const char *s = " IS NOT A WORD"; while ((*b++ = *s++) != 0) ; } say(msgbuf, 2); return 0; }
static u8 swap_tiles(void) { u16 k; u8 i, m[7]; if (G.nbag < 7) { say("TOO FEW TILES IN THE BAG", 2); return 0; } clear_all(); focus = F_SWAP; can_drag = 0; say("CLICK OR TYPE THE TILES TO EXCHANGE", 1);
  for (;;) { k = waitev(); if (!k || k == 27 || k == K68_F1 + 9) break; if (k == EV_RACK) { i = evi - 225; if (slot[i] != 255) slotused[i] ^= 1; } else if (k == 13 || k == K68_F1 + 1) { for (i = 0; i < 7; i++) m[i] = slotused[i]; if (!exchange(m)) { say("NO TILE IS MARKED", 2); continue; } take_all(); focus = F_BOARD; return 1; }
    else if (k == 8) { for (i = 0; i < 7; i++) slotused[i] = 0; } else { u8 c = (u8)(k & 127); if (k == '?') c = '@'; k &= ~MS; if (k == '?' || (k >= 'A' && k <= 'Z')) { i = slot_of(c - '@'); if (i != 255) slotused[i] = 1; else for (i = 0; i < 7; i++) if (slot[i] == c - '@') slotused[i] = 0; } } }
  take_all(); focus = F_BOARD; say("", 0); return 0; }
static void pause_(void) { u8 was = side, i, s[7], u[7], d = depth; const Play *h = hl; u16 k; if (!G.timed) { say("THIS GAME HAS NO CLOCK", 3); return; } running = 0; for (i = 0; i < 7; i++) { s[i] = slot[i]; u[i] = slotused[i]; slot[i] = 255; slotused[i] = 0; } side = P_PAUSE; depth = 1; say("THE CLOCKS ARE STOPPED", 1); do k = waitev(); while (k && k != 13 && k != 27 && k != ' ' && k != ('P' | MC)); for (i = 0; i < 7; i++) { slot[i] = s[i]; slotused[i] = u[i]; } hl = h; depth = d; side = was; before = (u16)m_frames; running = 1; say("", 0); }
static void look_unseen(void) { u8 d = depth; depth = 1; show(P_UNSEEN); waitev(); show(P_HIST); depth = d; }
static u8 turn_menu(void) { u8 m, i = 0; can_drag = 0; if (npend) mitem[i++] = "PLAY"; mitem[i] = "EXCHANGE"; mitem[i + 1] = "PASS"; mitem[i + 2] = "UNSEEN TILES"; mitem[i + 3] = "TAKE TILES BACK"; mitem[i + 4] = "OPTIONS"; mitem[i + 5] = "SAVE THE GAME"; mitem[i + 6] = "NEW GAME"; mitem[i + 7] = "QUIT MAGPIE"; m = menu("YOUR TURN", i + 8, 0); if (m == 255) return 0; if (i && !m) return enter(); m -= i;
  if (m == 0) return swap_tiles(); if (m == 1) { if (!sure("PASS THIS TURN?")) return 0; clear_all(); blankplay(PASS); return 1; } if (m == 2) look_unseen(); else if (m == 3) clear_all(); else if (m == 4) options(); else if (m == 5) save(); else if (m == 6) newgame(); else ask_quit(); return 0; }
static u8 person(void) { u16 k, b; u8 r, i; focus = F_BOARD; rack_show(G.rack[you]); clear_all(); down = 0; say("YOUR TURN", 1); t_str("yours\n");
  for (;;) { can_drag = 1; k = waitev(); if (!k) return 0; b = k & ~(MS | MC); r = 0;
    if (b == 13) r = enter(); else if (k == EV_SQ) click_square(evi);
    else if (k == EV_RACK) { i = evi - 225; if (slot[i] != 255 && !slotused[i]) held = held == i ? 255 : i; else if (slot[i] != 255 && slotused[i]) { for (r = 0; r < npend; r++) if (pslot[r] == i) { take_k(r); break; } r = 0; boxn = 0; preview(); } }
    else if (k == EV_DROP) drop_tile(); else if (k >= EV_ITEM && k < EV_ITEM + G.n) hl = &G.t[k - EV_ITEM].p; /* a line of the history: that play is lit up */ else if (k == EV_UNSEEN) look_unseen();
    else if (k == K68_F1 + 9) r = turn_menu(); else if (k == K68_F1 + 1) r = swap_tiles();
    else if (k == ('J' | MC) || k == ('J' | MC | MS)) shuffle(); else if (k == ('K' | MC)) arrange(); else if (k == ('P' | MC)) pause_();
    else if ((k & MC) && (b == K68_LEFT || b == K68_RIGHT)) { if (held == 255) { for (i = 0; i < 7 && (slotused[i] || slot[i] == 255); i++) ; if (i < 7) held = i; } else if (b == K68_LEFT ? held > 0 : held < 6) swap_slots(held, b == K68_LEFT ? held - 1 : held + 1); }
    else if (k & MC) ;
    else if (k == 27) clear_all();
    else if (b == K68_DOWN && npend) { take_all(); boxn = 0; arrow = 0; say("", 0); }
    else if (b == K68_UP || b == K68_DOWN || b == K68_LEFT || b == K68_RIGHT) { if (npend) continue; boxn = 0; say("", 0); if (!arrow) { arrow = 1; down = 0; cur = 0x77; if (!isopen(cur)) step(0, 1); } else if (b == K68_UP) cur -= cur >= 16 ? 16 : 0; else if (b == K68_DOWN) cur += cur < 224 ? 16 : 0; else if (b == K68_LEFT) cur -= cur & 15 ? 1 : 0; else cur += (cur & 15) < 14 ? 1 : 0; }
    else if (b == 9) { if (arrow) down ^= 1; else if (!boxn) { arrow = 1; down = 0; if (!npend) cur = 0x77; if (!isopen(cur)) step(0, 1); } }
    else if (k == 8 || k == 127) { if (boxn && !arrow) box_key(8); else if (npend) { npend--; slotused[pslot[npend]] = 0; cur = psq[npend]; if (!arrow) { arrow = 1; if (npend) down = (psq[0] ^ cur) & 0xF0 ? 1 : 0; } preview(); } else if (arrow) step(1, 1); }
    else if (arrow) { if (k == ' ') step(0, 1); else if (k == '?') { if (isopen(cur)) { lay_blank(cur); preview(); } } else if (b >= 'A' && b <= 'Z' && b == (k & 0xFFF)) type_letter((u8)(b - '@'), (k & MS) != 0); }
    else if (k < 127 || (b >= 'A' && b <= 'Z')) { if (!npend || boxn) box_key(k); }
    if (r) return r; } }
/* ---- MAGPIE's turn. On the clock a blank is fewer letters when time is short, and a search that takes a quarter of what is left is cut with the best play it has ---- */
volatile u8 blanktry, endlim, bagtry, bagdone; volatile u8 how_[8];    /* for the referee: the same as they were when the last play was made, and hurried, and the seed; the next search may have begun since */
#define BAGPLAYS 5
#define BAGTIME 30
#define ENDPLAY 40
#define ENDREVIEW 60
static u8 blank_letters(void) { s16 l = G.left[G.turn]; if (!running || !rk[0]) return 0; if (rk[0] > 1) return l < 25 ? 1 : l < 60 ? 4 : l < 150 ? 8 : 12; return l < 12 ? 1 : l < 25 ? 4 : l < 60 ? 8 : 0; }
/* MAGPIE against itself, after magpie-dos/shared/watch.h: it thinks first and then lets the last play stand for the pace chosen, counted from the moment that play was made. So a slow machine's
   thinking is part of that time, and a fast one's play stands as long as it takes to read it. The clocks run only while it thinks */
static const char *const paces[4] = {"PACE NORMAL", "PACE FAST", "STEP BY STEP", "PACE SLOW"};
static u8 watch_menu(void) { u8 k = 0; for (;;) { mitem[0] = pace == 2 ? "NEXT PLAY" : halt ? "GO ON" : "PAUSE"; mitem[1] = paces[pace]; mitem[2] = "UNSEEN TILES"; mitem[3] = "OPTIONS"; mitem[4] = "SAVE THE GAME"; mitem[5] = "NEW GAME"; mitem[6] = "QUIT MAGPIE"; k = menu("MAGPIE VS MAGPIE", 7, k); if (k != 1) break; pace = (pace + 1) & 3; }
  if (!k) { if (pace == 2) return 1; return !(halt ^= 1); } if (k == 2) look_unseen(); else if (k == 3) options(); else if (k == 4) save(); else if (k == 5) newgame(); else if (k == 6) ask_quit(); return 0; }
/* until the next play is due or asked for */
static void stand(void) { static const u8 stands[4] = {35, 18, 0, 70}; /* tenths of a second */ u16 k, b; u8 told = 1, seen_ = 0; heard = 0;       /* what has been said and drawn */
  for (;;) { if (told) say(pace == 2 ? "STEP BY STEP" : halt ? "PAUSED" : "", 3); told = 0; if (!seen_) ui(U_ALL); seen_ = 1; if (leave) return; k = nextev(); if (k) { if ((k = common(k)) == 0) { lit = m_frames; continue; } seen_ = 0; } else { if (qn) continue; if (!halt && pace != 2 && m_frames - lit >= (u16)(stands[pace] * hz) / 10) return; idles++; m_vsync(); continue; }
    b = k & ~(MS | MC); if (k == ' ' || k == ('P' | MC)) { if (pace == 2 || !(halt ^= 1)) return; told = 1; } else if (b == 13 || k == K68_RIGHT) { if (pace != 2) halt = 1; return; } else if (k == K68_F1 + 9) { if (watch_menu()) return; told = msg[0] != 'G' && msg[0] != 'C'; }
    else if (k >= EV_ITEM && k < EV_ITEM + G.n) hl = &G.t[k - EV_ITEM].p; else if (k == EV_UNSEEN) look_unseen(); else continue; lit = m_frames; } }
static void magpie(void) { static Play p; s16 l = G.left[G.turn]; can_drag = 0; focus = F_NONE; heard = 0; add(add(msgbuf, who_is(G.turn)), " IS THINKING"); say(msgbuf, 3); ui(U_ALL); simcut = 0; hurried = 0; shownsec = 0; since = (u16)m_frames; budget = running ? (l < 12 ? 3 : l / 4) * hz : 0; nseed = rnd(256); nseed |= rnd(256) << 8; nerf = WATCHED && !G.turn ? WATCHED - 1 : level; wanted = 1; blanks = blanktry = blank_letters(); endlim = bagtry = bagdone = 0;
  if (!nerf && !inbag) { endlim = ENDPLAY; endtry = 16; endticks = 30 * hz; if (running) { if (l < 20) endlim = 0; else { if (l < 160) endlim = (u8)(l >> 2); endticks = (l > 240 ? 240 : l) / 8 * hz; } } }
  busy = endlim || (!nerf && inbag == 1 && (!running || l >= 120)) ? B_DEEP : B_PLAY;
  if (endlim) { endgame(0, endlim); endlim = endused; endticks = 0; } else if (busy == B_DEEP) { u16 s = BAGTIME; if (running && l / 4 < BAGTIME) s = l / 4; bagtry = BAGPLAYS; bagdone = onebag(BAGPLAYS, G.turn, G.score[G.turn] - G.score[1 - G.turn], s * hz, 0); } else generate();
  if (simcut) hurried = 2; if (hurried && !WATCHED && waiting(27)) drop_events(); simcut = 0; busy = B_NONE; nerf = blanks = 0; p = top[0]; clock_run(); running = 0; took = (u16)m_frames - since; if (WATCHED) stand(); if (leave) return; how_[0] = endlim; how_[1] = bagtry; how_[2] = bagdone; how_[3] = blanktry; how_[4] = hurried; how_[5] = (u8)(nseed >> 8); how_[6] = (u8)nseed; game_commit(&p); t_str("magpie\n"); }
/* ---- looking back ---- */
static u8 analyze(u8 n) { u8 i, ok; Best *b = best_of(n); busy = B_LOOK; simcut = 0; endtry = MAXTOP; endrev = ENDREVIEW; game_analyze(n, NBEST); busy = B_NONE; ok = !simcut; simcut = 0; if (!ok) { G.t[n].rank = 0; return 0; } b->n = ntop; for (i = 0; i < ntop; i++) b->p[i] = top[i]; judge_static(n); return 1; }
/* one turn on the board: the position before it, and a play from the list laid on it. best: 0 the play made, 1.. the engine's choices */
static void show_play(void) { if (at >= G.n) { hl = 0; return; } shownplay = best ? best_of(at)->p[best - 1] : G.t[at].p; hl = &shownplay; }
static void show_turn(void) { static u8 r[27]; simming = 0; game_goto(at); best = 0; unpack_rack(&G.t[at], r); rack_show(r); if (G.t[at].rank && sim.turn != at) { judge_load(at); if (!sim.n) sim.arms = 0; } show_play(); say("", 0); }
static void sim_stop(void) { if (!simming) return; simming = 0; judge_save(); { u8 b = best; show_turn(); best = b; show_play(); } }
/* the play under or over the one looked at, as the list is shown */
static void next_best(u8 up, u8 n) { u8 i = 0; if (n) order(); if (best) while (i < n && ord[i++] != best) ; i = up ? i ? i - 1 : n : i < n ? i + 1 : 0; best = i ? ord[i - 1] : 0; show_play(); }
static void sim_begin(void) { if (!G.t[at].bag) return; if (sim.turn != at || !sim.arms || sim.plies != plies) judge_load(at); simming = 1; say("SIMMING.", 1); }
static void review(u8 from) { u16 k; u8 n, m = msel; at = from; side = P_MOVES; focus = F_NONE; can_drag = 0; sim.turn = 255; show_turn();
  for (;;) { if (simming) { static u32 drawn; u8 more; busy = B_SIM; cutkeys = 1; simcut = 0; if (!qn) { more = sim_step(); if (more) judge_save(); /* the grade goes along */ else if (!simcut) { sim_stop(); say("NOTHING LEFT TO LEARN", 3); } } simcut = 0; cutkeys = 0; busy = B_NONE; if (simming) { board_stash(0); if (m_frames != drawn || qn) { ui(U_PANEL); drawn = m_frames; } } else ui(U_ALL); k = nextev(); if (!k) { if (leave) break; continue; } if (k != K68_UP && k != K68_DOWN && k != ('M' | MC) && k != 27 && k != 13 && !(k >= EV_ITEM && k < EV_LETTER)) sim_stop(); k = common(k); if (!k && !leave) continue; } else k = waitev();
    if (!k) break; n = G.t[at].rank ? best_of(at)->n : 0;
    if (((k == K68_RIGHT) || k == ('F' | MC)) && at + 1 < G.n) { at++; show_turn(); } else if ((k == K68_LEFT || k == ('B' | MC)) && at) { at--; show_turn(); } else if (k == ('F' | MC | MS)) { at = G.n - 1; show_turn(); } else if (k == ('B' | MC | MS)) { at = 0; show_turn(); }
    else if (k == K68_DOWN || k == K68_UP) next_best(k == K68_UP, n); else if (k >= EV_ITEM && k <= EV_ITEM + n) { best = k - EV_ITEM; show_play(); }
    else if (k == 13 || k == ('M' | MC)) { if (!G.t[at].rank) { say("ANALYZING.", 3); ui(U_ALL); if (analyze(at)) show_turn(); else { show_turn(); say("NOT ANALYZED", 3); } } else if (simming) { sim_stop(); say("", 0); } else if (G.t[at].bag) sim_begin(); else say("THE ENDGAME IS SOLVED ALREADY", 3); }
    else if (k == ('E' | MC)) { if (G.t[at].bag) say("CTRL E IS FOR AN EMPTY BAG", 3); else { say("SOLVING.", 3); ui(U_ALL); analyze(at); show_turn(); } }
    else if (k == 27) { if (simming) sim_stop(); else break; } else if (k == K68_F1 + 9) break; }
  sim_stop(); side = P_SUM; msel = m; }
/* the finished game on the board again */
static void show_end(void) { game_goto(G.n); hl = 0; rack_show(G.rack[shower()]); }
/* the summary waits for a key or click, and after a second of quiet goes on with the simulation of the person's turns */
static u16 idle(void) { u16 k; u8 i; u32 t = m_frames; ui(U_ALL); for (;;) { if (leave) return 0; k = nextev(); if (k) { if ((k = common(k)) != 0) return k; t = m_frames; continue; } m_vsync(); if (m_frames - t < hz) continue; i = judge_next(); if (i == 255) return waitev(); busy = B_SIM; judging = i + 1; shownn = 65535; judge_run(i); busy = B_NONE; judging = 0; hl = 0; tally(); say("", 0); ui(U_ALL); if (!qn) t = m_frames - hz; } }
static u8 sum_menu(void) { u8 m; mitem[0] = "REVIEW"; mitem[1] = "NEW GAME"; mitem[2] = "SAVE THE GAME"; mitem[3] = "OPTIONS"; mitem[4] = "QUIT MAGPIE"; m = menu("GAME OVER", 5, 0); if (m == 1) leave = 2; if (m == 2) save(); if (m == 3) options(); if (m == 4) ask_quit(); return m == 0; }
static void after(void) { u8 i; u16 k; s16 d = G.score[0] - G.score[1]; whom = 0; focus = F_NONE; hl = 0; done = todo = 0; can_drag = 0; arrow = 0; npend = 0; for (i = 0; i < G.n; i++) if (ours(i)) todo++; tally(); msel = 0; sumtop = 0; side = P_SUM; phase = 0; t_str("over\n");
  if (WATCHED && d) { add(add(msgbuf, who_is(d < 0)), " WINS."); say(msgbuf, 1); } else say(d > 0 ? "YOU WIN!" : d ? "MAGPIE WINS." : "A TIE.", d >= 0);
  for (;;) { k = waitev(); if (!k) return; if (k == K68_F1 + 9) { if (sum_menu()) break; if (leave) return; } else if (k == 13 || k == ' ') break; else if (k >= EV_ITEM && k < EV_ITEM + G.n) hl = &G.t[k - EV_ITEM].p; }
  phase = 1; for (i = 0; i < G.n; i++) if (ours(i) && !G.t[i].rank) { say("ANALYZING.", 3); hl = 0; ui(U_PANEL); if (!analyze(i)) break; done++; tally(); } else if (ours(i)) done++;
  drop_events(); show_end(); phase = 2; msel = 0; say("", 0); t_str("summary\n");
  for (;;) { k = idle(); if (!k) return; if (k == K68_UP && msel) msel--; else if (k == K68_DOWN && msel < sum.nworst) msel++; else if (k == 9 && WATCHED) { whom ^= 1; msel = 0; tally(); } else if (k == 13 || (k >= EV_ITEM && k <= EV_ITEM + sum.nworst)) { if (k != 13) msel = k - EV_ITEM; if (G.n) review(msel ? sum.worst[msel - 1] : 0); if (leave) return; tally(); if (msel > sum.nworst) msel = 0; show_end(); say("", 0); } else if (k == K68_F1 + 9) { if (sum_menu() && G.n) { review(0); tally(); show_end(); } } } }
/* ---- options ---- */
/* where the tables lie in its place, the title can read them again beside the new screen; during a game they stay */
static void screen(void) { u8 r = m_open(lace ? S_LACE : S_HIRES, planes), f; if (r == 2 && (f = room_for(lace, planes)) != 0) { if (side != P_TITLE) { lace = scr.h >= 300; planes = scr.planes; say("NO ROOM FOR IT NOW. TRY IT AT THE TITLE", 2); return; } f = lace; r = planes; lace = scr.h >= 300; planes = scr.planes; if (!need_home()) { say("", 0); return; }
    lace = f; planes = r; tables_out(); r = m_open(lace ? S_LACE : S_HIRES, planes); if (r == 2) { lace = scr.h >= 300; planes = scr.planes; } if (!r) { lace = 0; planes = 2; if (!m_open(S_HIRES, 2)) { leave = 1; return; } } draw_name(); prog = 1; ui_full(); say("", 0); if (!words_in(lex)) { leave = 1; return; } if (r != 1) say("NOT ENOUGH MEMORY FOR THAT SCREEN", 2); draw_name(); return; }
  if (r != 1) { if (r) { lace = scr.h >= 300; planes = scr.planes; } else { lace = 0; planes = 2; if (!m_open(S_HIRES, 2)) { leave = 1; return; } } say("NOT ENOUGH MEMORY FOR THAT SCREEN", 2); } ui_full(); }
static void options(void) { u8 k = 0, i; const char *o[MITEMS]; for (i = 0; i < MITEMS; i++) o[i] = mitem[i]; inopt = 1; for (;;) { static const char *const pl[4] = {"SIM 1 PLY", "SIM 2 PLIES", "SIM 3 PLIES", "SIM 4 PLIES"};
    mitem[0] = light ? "COLORS LIGHT" : "COLORS DARK"; mitem[1] = nolabels ? "LABELS OFF" : "LABELS ON"; mitem[2] = nopoints ? "POINTS OFF" : "POINTS ON"; mitem[3] = upper ? "BLANKS UPPER CASE" : "BLANKS LOWER CASE"; mitem[4] = vowels ? "RACK VOWELS FIRST" : "RACK A-Z"; mitem[5] = d_styled ? "PLAYS STYLED" : "PLAYS WITH BRACKETS"; mitem[6] = pl[plies - 1]; mitem[7] = lace ? "SCREEN INTERLACED" : "SCREEN NORMAL"; mitem[8] = planes == 4 ? "16 COLORS, SLOWER" : "4 COLORS, FAST"; mitem[9] = "SAVE THE OPTIONS"; mitem[10] = "BACK";       /* every screen here has colors enough for styled plays (d_styles) */
    k = menu("OPTIONS", 11, k); if (k == 0) { light ^= 1; ui_full(); } else if (k == 1) { nolabels ^= 1; ui_full(); } else if (k == 2) { nopoints ^= 1; ui_full(); } else if (k == 3) { upper ^= 1; ui_full(); } else if (k == 4) { vowels ^= 1; arrange(); } else if (k == 5) { d_styled ^= 1; ui_full(); } else if (k == 6) plies = plies == 4 ? 1 : plies + 1; else if (k == 7) { lace ^= 1; screen(); } else if (k == 8) { planes = planes == 4 ? 2 : 4; screen(); } else if (k == 9) save_sets(); else break; if (leave) break; } inopt = 0; for (i = 0; i < MITEMS; i++) mitem[i] = o[i]; }
/* ---- the title ---- */
static const char *const levels[5] = {"FULL POWER", "RATED 2200", "RATED 1800", "RATED 1400", "RATED 1000"}, *const sides[2][5] = {{"MAGPIE 1: FULL POWER", "MAGPIE 1: RATED 2200", "MAGPIE 1: RATED 1800", "MAGPIE 1: RATED 1400", "MAGPIE 1: RATED 1000"}, {"MAGPIE 2: FULL POWER", "MAGPIE 2: RATED 2200", "MAGPIE 2: RATED 1800", "MAGPIE 2: RATED 1400", "MAGPIE 2: RATED 1000"}}, *const firsts[3] = {"DRAW FOR FIRST", "YOU START", "MAGPIE STARTS"}, *const cnames[4] = {"UNTIMED", "5 MINUTES EACH", "10 MINUTES EACH", "25 MINUTES EACH"};
static void draw_name(void) { static const u8 name[6] = {13, 1, 7, 16, 9, 5}; static Play p; u8 i; board_clear(); npend = 0; arrow = 0; held = 255; focus = F_NONE; for (i = 0; i < 16; i++) p.t[i] = 0; p.dir = ACROSS; p.sq = 0x73; p.len = p.n = 6; for (i = 0; i < 6; i++) p.t[i] = name[i]; hl = &p; for (i = 0; i < 7; i++) { slot[i] = 255; slotused[i] = 0; } }
static void harder(u8 *l) { *l = *l == 4 ? 0 : *l + 1; }
/* after the first time NEW GAME is what is chosen, not the game put aside */
static u8 title(void) { static u8 again; u8 k, o, s = again ? (canload != 0) + lastin : 0, m; again = 1; G.over = 1; draw_name(); side = P_TITLE; phase = 0; can_drag = 0; t_str("title\n"); for (;;) { m = 0; if (canload) mitem[m++] = canload == 1 ? "GO ON WITH THE GAME" : "THE LAST GAME"; if (lastin) mitem[m++] = "THE LAST GAME"; o = m; mitem[m++] = "NEW GAME"; mitem[m++] = watch ? "MAGPIE VS MAGPIE" : "YOU VS MAGPIE"; mitem[m++] = watch ? sides[0][lev1] : levels[level]; mitem[m++] = watch ? sides[1][level] : firsts[first]; mitem[m++] = cnames[clk]; if (watch) mitem[m++] = paces[pace]; mitem[m++] = "OPTIONS"; if (have[0] && have[1]) mitem[m++] = lex ? "WORDS: CSW24" : "WORDS: NWL23"; mitem[m] = "QUIT";
    k = menu("", m + 1, s); if (leave) return 0; if (k == 255) continue; s = k; say("", 0); if (k < o) { hl = 0; return k + 1; } k -= o; if (k == 0) { if ((level || (watch && lev1)) && !want_know()) { level = 0; if (watch) lev1 = 0; continue; } hl = 0; return 0; }
    if (k == 1) { watch ^= 1; continue; } if (k == 2) { harder(watch ? &lev1 : &level); continue; } if (k == 3) { if (watch) harder(&level); else first = first == 2 ? 0 : first + 1; continue; } if (k == 4) { clk = (clk + 1) & 3; continue; } if (watch && k-- == 5) { pace = (pace + 1) & 3; continue; }
    if (k == 5) options(); else if (k == 6 && have[0] && have[1]) { u8 to = lex ^ 1; if (!need_home()) { say("", 0); continue; } if (!words_in(to)) { const char *why = msg; if (!words_in(to ^ 1)) { leave = 1; return 0; } say(why, 2); } draw_name(); } else { leave = 1; return 0; } } }
/* the disk with the table for the rated players, if it is not on this one; or the program's own again. Returns 0 if the person gives up */
u8 ask_disk(u8 second) { u16 k; u8 was = side, d = depth, n = mn; const char *t = mtitle; side = P_MENU; mn = 0; can_drag = 0; mtitle = second ? "RATED PLAYERS" : "CHANGE THE DISK"; depth = 1; say(second ? "INSERT THE DISK MAGPIE2 AND PRESS ENTER" : "INSERT THE DISK MAGPIE AND PRESS ENTER", 1); do k = waitev(); while (k && k != 13 && k != 27); depth = d; side = was; mn = n; mtitle = t; return k == 13; }
u8 need_home(void) { while (!m_there()) if (!ask_disk(0)) return 0; return 1; }
static void play(void) { static Play last; u8 r; if ((r = title()) != 0) { u8 l; if (r == 2) l = lastlex; else l = fp->lex; { if (l != lex) { if (have[l] && !need_home()) { say("", 0); return; } if (!have[l] || !words_in(l)) { if (lex == l && !words_in(lex ^ 1)) leave = 1; say("THAT GAME'S WORDS ARE NOT HERE", 2); return; } }
    if (r == 2) { plies = lastplies; level = lastlevel; } else { G = fp->g; plies = fp->plies ? fp->plies : 2; level = fp->spare[0] > 4 ? 0 : fp->spare[0]; lastin = 0; infile = 1; } if (WATCHED) lev1 = WATCHED - 1; if ((level || (WATCHED && lev1)) && !want_know()) { level = 0; if (WATCHED) { lev1 = 0; WATCHED = 1; } } } game_goto(G.n); } else { if (leave) return; lastin = infile = 0; game_new((u16)(m_frames * 31 + 1), first == 0 || watch ? (u8)(m_frames & 1) : first - 1); WATCHED = watch ? 1 + lev1 : 0; G.timed = minutes[clk]; G.left[0] = G.left[1] = (s16)G.timed * 60; G.frac[0] = G.frac[1] = 0; }
  judge_clear(); for (r = 0; r < G.n; r++) G.t[r].rank = 0; phase = 0; sim.arms = 0; sim.turn = 255; before = (u16)m_frames; cur = 0x77; down = 0; side = P_HIST; focus = F_NONE; you = 0; canload = 0; rack_show(G.rack[shower()]); halt = 0; lit = m_frames;
  while (!G.over) { game_ready(); running = G.timed != 0; before = (u16)m_frames; if (!WATCHED && G.turn == you) { r = person(); clock_run(); running = 0; if (leave == 3) break; if (!r) return; last = pv; focus = F_NONE; npend = 0; arrow = 0; game_commit(&last); } else { focus = F_NONE; magpie(); if (leave == 3) break; if (leave) return; last = G.t[G.n - 1].p; } if (G.over && G.timed) overtime(); hl = &last; lit = m_frames; rack_show(G.rack[shower()]); }
  if (leave == 3) { leave = 0; G.over = 1; clear_all(); }
  after(); if (G.over) { if (savedkind == 1 && !infile) { lastin = 1; lastlex = lex; lastplies = plies; lastlevel = level; } else to_file(); } }
/* MAGPIE TEST in a shell: it plays both sides of a game, writes it to MAGPIE.test, does the same with the other lexicon if it is there (MAGPIE.tes2) and ends. test/play.c's CHECK looks at that file */
void selftest(void) { static char name_[] = "MAGPIE.test"; hz = m_hz; again: game_new(12345, 0); WATCHED = 0; judge_clear(); G.timed = 0; you = 0; side = P_HIST; phase = 0; level = 0; rack_show(G.rack[you]); while (!G.over) { u8 w = G.turn; game_ready(); you = 1 - w; magpie(); you = 0; shownplay = G.t[G.n - 1].p; hl = &shownplay; rack_show(G.rack[you]); t_num(w); t_str(" took "); t_num(m_ms(took)); t_str(" ms\n"); } ui(U_ALL); m_quiet(1); fp->magic = MAGIC; fp->size = sizeof(File); fp->lex = lex; fp->g = G; m_save(name_, fp, sizeof(File)); t_str("tested\n"); if (name_[10] == 't' && have[lex ^ 1] && tables(lex ^ 1)) { name_[10] = '2'; goto again; } }
void run(void) { u8 r; hz = m_hz; r = load(); savedkind = canload = r; for (;;) { leave = 0; play(); if (leave == 1) break; if (leave) say("", 0); canload = savedkind; } }
void sets_first(void) { u8 l = lex; load_sets(); if (lex > 1) lex = l; }
