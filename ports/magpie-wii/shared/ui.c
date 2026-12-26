/* The game: the title, a turn by keys, move box and mouse as in MAGPIEdx (../../DESKTOP.md), MAGPIE's turn, the review. It changes the state in app.h and calls show(); it draws nothing itself */
#include <string.h>
#include "app.h"
#include "sim.h"
#include "input.h"
#include "../screen/vid.h"
#ifdef N64UI
#include "../wii/pad.h"
#endif
#ifndef LOWTIME                 /* 5150: a clock below this many seconds makes MAGPIE try a blank as a few letters only. 0: never needed */
#define LOWTIME 0
#endif
#ifndef ENDPLAY                 /* searches for an endgame in play and in the review, and what Ctrl+E allows */
#define ENDPLAY 100
#define ENDREVIEW 200
#define ENDDEEP 250
#endif
#ifndef BAGPLAYS                /* one tile in the bag: plays to compare, and the seconds they may take */
#define BAGPLAYS 8
#define BAGTIME 60
#endif
#define PEGTIME (LOWTIME < 30 ? 60 : 2 * LOWTIME)       /* with less than this on its clock MAGPIE leaves that search out */
u8 thinking; u8 side, phase, plies = 2, you, hz = 60, np, psq[7], ptile[7], pslot[7], cur = 0x77, tarrow, slot[7], used[7], rmark, held = 255, bn, msgc, mn, msel, at, best, simming, viewn = 255, done, todo, top_row, pvr, leave, myturn, choosing, watching, hold; const Play *hl; Drag drag; char box[28]; const char *msg, *mtitle, *mitem[14], *lexname = "", *notice; Play pv; Summary sum;
volatile u8 blanktry, bagtry, bagdone, endtry_play; volatile COUNT endlim;     /* what MAGPIE's last turn was allowed: the referee reads them */
static u8 modal; static Play last;
#ifdef FEWBEST                  /* the plays of one side only are kept for the review: the other side's turns are gone over when they are asked for */
#define ALLSIDES 0
#else
#define ALLSIDES watching
#endif
static char mbuf[40]; void say(const char *s, u8 c) { u8 i; for (i = 0; i < 39 && s[i]; i++) mbuf[i] = s[i]; mbuf[i] = 0; msg = mbuf; msgc = c; } static void says(const char *a, const char *b, u8 c) { s_start(); s_str(a); s_str(b); say(line, c); }
#ifndef TWOBLANK                /* two blanks are tried as so many letters only, those the leaves like best with the rack; 0: as all of them */
#define TWOBLANK 0
#endif
#ifndef SIMPIECE                /* samples between two looks at the screen, at most; and no more than two of its refreshes, the drawing takes time from them */
#define SIMPIECE 100
#endif
/* ---- the clocks: whoever is to move pays for the time ---- */
static u16 before; static u8 running; static const u8 minutes[4] = {0, 5, 10, 25};
static void clock_run(void) { u16 n = v_ticks(), d = n - before; u8 p = G.turn; before = n; if (!running) return; d += G.frac[p]; while (d >= hz) { d -= hz; G.left[p]--; } G.frac[p] = (u8)d; }
/* cutkeys 255: anything the person does ends the search; 1: only Esc, which the target's interrupt sees. The release of the button that began a search is an event too */
void think_tick(void) FAR { if (cutkeys == 255 && in_ready()) simcut = 1; if (running) clock_run();
#ifdef N64UI
  { extern void meanwhile(void); meanwhile(); }       /* working() waits for the next picture here */
#else
  working();
#endif
  }
/* ten points for each minute over, or part of one */
static void overtime(void) { u8 p; s16 l, pen; for (p = 0; p < 2; p++) { l = G.left[p]; pen = 0; while (l < 0) { l += 60; pen += 10; } G.score[p] -= pen; G.last[p] -= pen; } }
/* ---- waiting for something to happen ---- */
static u8 (*idle)(void);        /* what is done meanwhile, a piece at a time; returns 0 if there is nothing to do */
static u16 limit;               /* if not 0: after so many 60ths of a second an IN_TIME */
static u8 sure(const char *t); static void keylist(void); static void newmode(void); static void newgame(void);
#ifdef LAZY                     /* a slow machine: the picture is gone over only when something has happened */
u8 redraw; static u8 button, moving; static s16 sec;     /* redraw: a state has been changed out of turn, show() is due; button: the mouse's is down; moving: the last event was a dragged tile's */
#define SHOWN() { if (first == 2 && !redraw) show_float(); else if (first || redraw) { show(); sec = G.left[G.turn]; } else if (running && G.left[G.turn] != sec) { sec = G.left[G.turn]; clock_show(); } first = redraw = 0; }
#define FIRST_ (moving && drag.on ? 2 : 1)
#define AGAIN redraw = 1;        /* a menu or the keys have come and gone within wait_event() */
#else
#define AGAIN
#define SHOWN() show();
#define FIRST_ 1
#endif
static u8 tosave, glex;         /* tosave: G is not on the disk: 1 it should be, 2 that has failed. glex: its words */
static u8 save_now(void) { u8 l = opt.lex; if (!tosave) return 1; opt.lex = glex; tosave = game_save() ? 0 : 2; opt.lex = l; return !tosave; }
#ifdef LAZY                     /* the game is written to disk when the person has not touched anything for a second and a half, and when it is left: a second's work on a 5150 */
static u8 inmem;                /* G is the game to go on with */
/* never while the review goes on: files.c and the simulation's copy of the board share their room. It is written before that, in after() */
#define IDLE_SAVE if (tosave == 1 && !slow_disk && (!G.over || side == P_SUM && !phase) && !drag.on && (u16)(v_ticks() - t0) > 90) { clock_run(); if (!save_now()) { say("CANNOT WRITE THE FILE", 2); first = 1; } before = v_ticks(); }
#define KEEP_GAME { tosave = inmem = 1; glex = opt.lex; }
#else
#define inmem tosave            /* if it could not be written */
#define IDLE_SAVE
#define KEEP_GAME { tosave = 1; glex = opt.lex; save_now(); }
#endif
#define NOLIMIT(what) { u16 l = limit; limit = 0; what; limit = l; t0 = v_ticks(); first = 1; }     /* a question asked meanwhile has all the time there is */
#ifdef N64UI
/* what the console itself has to say: HOME, its two buttons, a remote that has gone. 1: done with, and the picture is to be made again */
static u8 inhouse; static void paused(void); u8 own(Event *e);
#endif
/* a click on the panel, as the key or the line it stands for */
static void onpanel(Event *e) { u8 i; for (i = 0; i < nregs; i++) if (e->x >= regs[i].x && e->x < regs[i].x + regs[i].w && e->y >= regs[i].y && e->y < regs[i].y + regs[i].h) { if (regs[i].kind == REG_ITEM) { e->type = IN_ITEM; e->key = regs[i].val; } else { e->type = IN_KEY; e->key = regs[i].val; e->mods = regs[i].mods; } break; } }
static void wait_event(Event *e) { u8 i, first = FIRST_; u16 t0 = v_ticks(); for (;;) { clock_run(); SHOWN() if (leave) { e->type = IN_KEY; e->key = KEY_ESC; e->mods = 0; return; }
    if (!in_get(e)) { if (limit && (u16)(v_ticks() - t0) > limit) { e->type = IN_TIME; return; } IDLE_SAVE if (idle && (*idle)()) first = 1; else working(); continue; }
#ifdef LAZY
    if (e->type == IN_DOWN) button = 1; else if (e->type == IN_UP) button = 0; if (e->type == IN_MOVE && !button) { show_float(); continue; } moving = e->type == IN_MOVE && drag.on;
#endif
    if (e->type == IN_DOWN) onpanel(e);
#ifdef N64UI
    if (e->type == IN_KEY && e->key >= KEY_HOUSE && e->key <= KEY_GONE) { u8 k; NOLIMIT(k = own(e)) if (k) continue; }
#endif
    if (e->type == IN_KEY && !(drag.on)) { u8 c = (e->mods & MOD_CTRL) != 0; if (c && e->key == 'q') { NOLIMIT(if (side == P_TITLE || (!modal && sure("LEAVE MAGPIE?"))) leave = 2;) AGAIN continue; } if (c && e->key == 's') { if (!G.over && side != P_TITLE) { u8 ok = game_save(); say(ok ? "GAME SAVED" : "CANNOT WRITE THE FILE", ok ? 1 : 2); } before = v_ticks(); first = 1; continue; }
      if (!modal && (e->key == KEY_F1 || (c && e->key == '/'))) { NOLIMIT(keylist()) AGAIN continue; } if (!modal && c && e->key == 'n' && side != P_TITLE) { NOLIMIT(newgame()) AGAIN continue; } }
    return; } }
/* a list to choose from: 255 for Esc */
static u8 menu(const char *title, u8 n, u8 start) { u8 was = side, k, r; const char *t0 = mtitle; u8 n0 = mn; Event e; mtitle = title; mn = n; msel = start; if (side != P_TITLE) side = P_MENU; modal++;
  for (;;) { wait_event(&e); if (e.type == IN_TIME) { r = 254; break; } if (e.type == IN_ITEM) { r = msel = e.key; break; } if (e.type == IN_MOVE) { Event q = e; onpanel(&q); if (q.type == IN_ITEM && q.key < n) msel = q.key; continue; } if (e.type != IN_KEY) continue; k = e.key; if (k == KEY_UP) msel = msel ? msel - 1 : n - 1; else if (k == KEY_DOWN) msel = msel + 1 < n ? msel + 1 : 0; else if (k == KEY_HOME) msel = 0; else if (k == KEY_END) msel = n - 1; else if (k == KEY_ENTER) { r = msel; break; } else if (k == KEY_ESC || k == KEY_F10) { r = 255; break; } else if (side == P_TITLE && k == KEY_F1) { modal--; keylist(); modal++; } }
  modal--; mtitle = t0; mn = n0; side = was; return leave ? 255 : r; }
static u8 sure(const char *t) { u8 s = msel, r; const char *a = mitem[0], *b = mitem[1]; mitem[0] = "NO"; mitem[1] = "YES"; r = side == P_TITLE; if (r) side = P_HIST; { u8 q = menu(t, 2, 0) == 1; if (r) side = P_TITLE; mitem[0] = a; mitem[1] = b; msel = s; return q; } }
static void keylist(void) { u8 was = side; Event e; side = P_KEYS; keypage = 0; modal++; for (;;) { wait_event(&e); if (e.type == IN_KEY && (e.key == KEY_ESC || e.key == KEY_F1 || e.key == KEY_F10)) break; if (e.type == IN_DOWN || (e.type == IN_KEY && (e.key == KEY_ENTER || e.key == ' ' || e.key == KEY_PGDN || e.key == KEY_PGUP || e.key == KEY_DOWN || e.key == KEY_UP))) { if ((keypage & 128) && !(keypage & 127) && e.key != KEY_PGUP) { if (e.type == IN_KEY && (e.key == KEY_DOWN || e.key == KEY_UP)) continue; break; } keypage = keypage & 128 ? 0 : (keypage & 127) + 1; } } modal--; side = was; }
/* another game. One that is being played can be gone on with from the title, so nothing is lost by it */
static void newgame(void) { static const char *const it[3] = {"YES, NEW GAME", "REVIEW GAME", "CONTINUE GAME"}; u8 s = msel, i; if (!G.n || G.over) { leave = 1; return; } for (i = 0; i < 3; i++) mitem[i] = it[i]; i = menu("NEW GAME?", 3, 0); if (!i) leave = 1; else if (i == 1) leave = 3; msel = s; }
/* ---- the rack ---- */
static u8 place_of(u8 t) { if (t == 255) return 99; if (!t) return 98; return opt.vowels && !(t == 1 || t == 5 || t == 9 || t == 15 || t == 21) ? t + 32 : t; }
static void swap_slots(u8 i, u8 j) { u8 t, k; if (i == j) return; t = slot[i]; slot[i] = slot[j]; slot[j] = t; t = used[i]; used[i] = used[j]; used[j] = t; t = rmark; rmark &= (u8)~(1 << i | 1 << j); if (t >> i & 1) rmark |= 1 << j; if (t >> j & 1) rmark |= 1 << i; for (k = 0; k < np; k++) if (pslot[k] == i) pslot[k] = j; else if (pslot[k] == j) pslot[k] = i; if (held == i) held = j; else if (held == j) held = i; }
static void arrange(void) { u8 i, j; for (i = 1; i < 7; i++) for (j = i; j && place_of(slot[j - 1]) > place_of(slot[j]); j--) swap_slots(j, j - 1); }
static void rack_show(const u8 *r) { u8 i, j, n = 0; for (i = 1; i < 28; i++) { u8 t = i == 27 ? 0 : i; for (j = 0; j < r[t]; j++) slot[n++] = t; } while (n < 7) slot[n++] = 255; for (i = 0; i < 7; i++) used[i] = 0; rmark = 0; held = 255; arrange(); }
/* the rack as the person left it; with new tiles it is put in order again, as in MAGPIEdx */
static void rack_refill(const u8 *r) { u8 i, fresh = 0, c[27]; for (i = 0; i < 27; i++) c[i] = r[i]; for (i = 0; i < 7; i++) if (slot[i] != 255) { if (used[i] || !c[slot[i]]) slot[i] = 255; else c[slot[i]]--; used[i] = 0; } for (i = 0; i < 7; i++) if (slot[i] == 255) { u8 t; for (t = 0; t < 27; t++) if (c[t]) { c[t]--; slot[i] = t; fresh = 1; break; } } rmark = 0; held = 255; if (fresh) arrange(); }
static void mix(void) { u8 i; for (i = 6; i; i--) swap_slots(i, (u8)((v_ticks() * 7U + i * 13U + slot[i]) % (i + 1U))); }
static void slot_to(u8 from, u8 before_) { u8 to = before_ > from ? before_ - 1 : before_; while (from < to) { swap_slots(from, from + 1); from++; } while (from > to) { swap_slots(from, from - 1); from--; } }
/* ---- tiles on the board ---- */
static u8 beyond(u8 i) { return (i & 15) == 15 || i >= 240; }
static u8 laid_at(u8 i) { u8 k; for (k = 0; k < np; k++) if (psq[k] == i) return k; return 255; }
static u8 open_(u8 i) { return !let[0][i] && laid_at(i) == 255; }
static void preview(void) { pvr = E_LINE; if (np) pvr = check_play(psq, ptile, np, &pv); if (!np) say("", 3); else if (pvr == E_LINE) say("NOT IN ONE LINE", 3); else if (pvr == E_GAP) say("THERE IS A GAP", 3); else if (pvr == E_TOUCH) say(onboard ? "MUST TOUCH A TILE" : "MUST COVER THE CENTER", 3); else say("", 3); }
static void take(u8 k) { used[pslot[k]] = 0; np--; for (; k < np; k++) { psq[k] = psq[k + 1]; ptile[k] = ptile[k + 1]; pslot[k] = pslot[k + 1]; } }
static void take_all(void) { while (np) take(np - 1); rmark = 0; }
static void put_tile(u8 sq, u8 tile, u8 s) { if (np == 7 || !open_(sq) || used[s] || slot[s] == 255) return; psq[np] = sq; ptile[np] = tile; pslot[np++] = s; used[s] = 1; if (held == s) held = 255; }
static u8 has(u8 t) { u8 i; for (i = 0; i < 7; i++) if (slot[i] == t && !used[i]) return i; return 255; }
static void advance(void) { u8 i = cur; do i += tarrow == 2 ? 16 : 1; while (!beyond(i) && !open_(i)); if (beyond(i)) tarrow = 0; else cur = i; }
#ifdef N64UI                    /* the letters stand in rows of six; it begins at E, whatever the board: no hint */
static u8 letter_wanted(void) { u8 was = side, r = 0, p = letterpick = 4; Event e; side = P_LETTERS; modal++; say("A LETTER FOR THE BLANK", 1); for (;;) { letterpick = p; wait_event(&e); if (e.type == IN_ITEM) { r = e.key + 1; break; } if (e.type == IN_MOVE) { onpanel(&e); if (e.type == IN_ITEM) p = e.key; continue; } if (e.type != IN_KEY) continue; if (e.key >= 'a' && e.key <= 'z') { r = e.key - 96; break; } if (e.key == KEY_ESC) break; if (e.key == KEY_ENTER) { r = p + 1; break; }
    if (e.key == KEY_LEFT) p = p ? p - 1 : 25; else if (e.key == KEY_RIGHT) p = p < 25 ? p + 1 : 0; else if (e.key == KEY_UP) p = p > 5 ? p - 6 : p < 2 ? p + 24 : p + 18; else if (e.key == KEY_DOWN) p = p < 20 ? p + 6 : p % 6; } modal--; side = was; say("", 3); return r; }
#else
static u8 letter_wanted(void) { u8 was = side, r = 0; Event e; side = P_LETTERS; modal++; say("A LETTER FOR THE BLANK", 1); for (;;) { wait_event(&e); if (e.type != IN_KEY) continue; if (e.key == KEY_ESC) break; if (e.key >= 'a' && e.key <= 'z' && !(e.mods & (MOD_CTRL | MOD_ALT))) { r = e.key - 96; break; } } modal--; side = was; say("", 3); return r; }
#endif
/* a tile from the rack to a square; a blank asks its letter */
static void drop_tile(u8 s, u8 sq) { u8 t = slot[s]; if (t == 255 || used[s] || !open_(sq)) return; held = 255; if (!t) { t = letter_wanted(); if (!t) { preview(); return; } t |= BLANK; } put_tile(sq, t, s); if (tarrow && cur == sq) advance(); preview(); }
static void type_letter(u8 l, u8 blank) { u8 s, b = has(0); s = has(l); if (blank && b != 255) s = 255; if (s != 255) put_tile(cur, l, s); else if (b != 255) put_tile(cur, l | BLANK, b); else return; advance(); preview(); }
#ifdef N64UI                    /* the pad's arrow is always there in the person's turn */
static u8 cur_near(void);
#define PADARROW (myturn && viewn == 255 && cur_near())
#else
#define PADARROW 0
#endif
#ifdef N64UI                    /* the arrow to the nearest free square, if it is on a tile */
static u8 cur_near(void) { u8 i, b = 255, k = 255; s16 r, c; if (open_(cur)) return 1; for (i = 0; i < 240; i++) if (!beyond(i) && open_(i)) { r = (i >> 4) - (cur >> 4); c = (i & 15) - (cur & 15); if (r < 0) r = -r; if (c < 0) c = -c; if (r + c < b) { b = r + c; k = i; } } if (k == 255) return 0; cur = k; return 1; }
#endif
/* ---- the move box: 8D RETAINS, ex ABC, pass ---- */
#define B_OK 0
#define B_PART 1                /* not a move yet */
#define B_OFF 2                 /* runs off the board */
#define B_TILE 3                /* not on the rack */
#define B_CLASH 4               /* another tile lies there */
#define B_EX 5
#define B_PASS 6
static u8 bad;                  /* the letter it is about */
static u8 word_is(const char *w) { u8 i; for (i = 0; w[i]; i++) if (i >= bn || (box[i] & 0xDF) != w[i]) return 0; return i == bn || box[i] == ' ' ? i : 0; }
static u8 box_read(void) { u8 i = 0, r = 0, c = 255, d, t, sq, n; take_all(); while (i < bn && box[i] == ' ') i++; if (word_is("PASS")) return B_PASS; if ((n = word_is("EX")) != 0 || (n = word_is("EXCH")) != 0 || (n = word_is("EXCHANGE")) != 0) { for (i = n; i < bn; i++) { if (box[i] == ' ') continue; t = box[i] == '?' || box[i] == '.' ? 0 : (u8)((box[i] & 0xDF) - 64); if (t > 26) return B_PART; for (d = 0; d < 7; d++) if (slot[d] == t && !(rmark >> d & 1)) break; if (d == 7) { bad = t; return B_TILE; } rmark |= 1 << d; } return rmark ? B_EX : B_PART; }
  d = !(box[i] >= '0' && box[i] <= '9'); if (d) c = (box[i++] & 0xDF) - 'A'; while (i < bn && box[i] >= '0' && box[i] <= '9') r = (u8)(r * 10 + box[i++] - '0'); if (!d && i < bn) c = (box[i++] & 0xDF) - 'A'; if (i > bn || !r || c == 255) return B_PART; if (r > 15 || c > 14) return B_OFF; if (i < bn && box[i] != ' ') return B_PART; sq = (u8)((r - 1) << 4 | c); n = 0;
  for (; i < bn; i++) { if (box[i] == ' ' || box[i] == '(' || box[i] == ')') continue; if (beyond(sq)) return B_OFF; if (let[0][sq]) { if (box[i] != '.' && (box[i] & 0xDF) - 64 != (let[0][sq] & 31)) return B_CLASH; } else { u8 s; if (box[i] == '.' || box[i] == '?') return B_CLASH; t = (box[i] & 0xDF) - 64; s = box[i] >= 'a' ? 255 : has(t); if (s != 255) put_tile(sq, t, s); else if ((s = has(0)) != 255) put_tile(sq, t | BLANK, s); else if ((s = has(t)) != 255) put_tile(sq, t, s); else { bad = t; return B_TILE; } } n++; sq += d ? 16 : 1; }
  return n ? B_OK : B_PART; }
static void box_say(u8 r) { if (r == B_OFF) say("THAT IS OFF THE BOARD", 2); else if (r == B_CLASH) say("THERE IS ANOTHER LETTER", 2); else if (r == B_TILE) { s_start(); s_str("NO "); s_ch(bad ? '@' + bad : '?'); s_str(" ON THE RACK"); say(line, 2); } else if (r == B_OK) preview(); else say("", 3); }
static void box_key(char c) { if (bn < 26) { box[bn++] = c; box[bn] = 0; } box_say(box_read()); }
static void clear_all(void) { take_all(); tarrow = 0; held = 255; bn = 0; box[0] = 0; preview(); }
/* ---- plays ---- */
static u8 try_play(void) { u8 i; if (!np) { say("NO MOVE YET", 3); return 0; } pvr = check_play(psq, ptile, np, &pv); if (pvr == OK) return 1; if (pvr != E_WORD) { preview(); return 0; } s_start(); for (i = 0; i < 16 && badword[i]; i++) s_ch('@' + badword[i]); s_str(" IS NOT A WORD"); say(line, 2); return 0; }
static u8 exchange_marked(void) { u8 i, n = 0; if (G.nbag < 7) { say("UNDER 7 TILES IN THE BAG", 2); return 0; } for (i = 0; i < 16; i++) pv.t[i] = 0; for (i = 0; i < 7; i++) if ((rmark >> i & 1) && slot[i] != 255) { pv.t[n++] = slot[i]; used[i] = 1; } if (!n) return 0; pv.dir = EXCHANGE; pv.sq = 0; pv.score = 0; pv.len = pv.n = n; pv.eq = leave_after(&pv); return 1; }
static u8 pass(void) { u8 i; take_all(); for (i = 0; i < 16; i++) pv.t[i] = 0; pv.dir = PASS; pv.sq = pv.len = pv.n = 0; pv.score = 0; pv.eq = 0; return 1; }
static u8 commit(void) { u8 r; if (!bn) return try_play(); r = box_read(); if (r == B_EX) return exchange_marked(); if (r == B_PASS) return pass(); if (r == B_OK) return try_play(); if (r == B_PART) say("LIKE 8D WORD OR ex ABC", 3); else box_say(r); return 0; }
/* EXCHANGE in the menu: tiles marked by click, by letter, or with the arrows and Space */
static u8 choose_exchange(void) { Event e; u8 s, k; if (G.nbag < 7) { say("UNDER 7 TILES IN THE BAG", 2); return 0; } clear_all(); choosing = 1; modal++; say("MARK TILES TO EXCHANGE", 1);
  for (;;) { wait_event(&e); s = 255; if (e.type == IN_DOWN) s = hit_slot(e.x, e.y); else if (e.type == IN_KEY) { k = e.key; if (k == KEY_ESC) { rmark = 0; s = 254; } else if (k == KEY_ENTER) { if (exchange_marked()) { choosing = 0; modal--; held = 255; return 1; } say("MARK A TILE FIRST", 3); } else if (k == KEY_LEFT || k == KEY_RIGHT) held = held == 255 ? 0 : (u8)((held + (k == KEY_LEFT ? 6 : 1)) % 7); else if (k == ' ' && held != 255) s = held;
#ifdef N64UI
      else if (k == ' ') held = 0; else if (k >= KEY_SLOT && k < KEY_SLOT + 7) s = k - KEY_SLOT;
#endif
      else if ((k >= 'a' && k <= 'z') || k == '?') { u8 t = k == '?' ? 0 : k - 96, i; for (i = 0; i < 7 && s == 255; i++) if (slot[i] == t && !(rmark >> i & 1)) s = i; for (i = 0; i < 7 && s == 255; i++) if (slot[i] == t) s = i; } }
    if (s == 254) { choosing = 0; modal--; held = 255; preview(); return 0; } if (s < 7 && slot[s] != 255) rmark ^= 1 << s; } }
/* ---- an earlier turn looked at during the game ---- */
static void look_at(u8 n) { static u8 r[27], own[7]; u8 i; clear_all(); if (viewn == 255) { if (n >= G.n) return; for (i = 0; i < 7; i++) own[i] = slot[i]; } if (n >= G.n) { viewn = 255; hl = 0; game_goto(G.n); see(); if (G.n) { last = G.t[G.n - 1].p; hl = &last; } for (i = 0; i < 7; i++) slot[i] = own[i]; say("", 3); return; } viewn = n; hl = 0; game_goto(n); see(); last = G.t[n].p; hl = &last; if (watching || whose(n) == you) { unpack_rack(&G.t[n], r); rack_show(r); } else for (i = 0; i < 7; i++) slot[i] = 255; s_start(); s_str("TURN "); s_num(n + 1, 0); s_str(" OF "); s_num(G.n, 0); say(line, 1); }
/* ---- options ---- */
static const char *const plnames[5] = {"SIM 1 PLY", "SIM 2 PLIES", "SIM 3 PLIES", "SIM 4 PLIES", "SIM 5 PLIES"}, *const modes[8] = {"CGA 320X200 4 COLORS", "CGA 640X200 2 COLORS", "HERCULES 720X348", "EGA 640X350 16 COLORS", "VGA 640X480 16 COLORS"
#ifdef BIGMODES
  , "SVGA 640X480 256", "SVGA 800X600 256", "SVGA 1024X768 256"};
static const char *const marks[5] = {"BLANKS INSET SQUARE", "BLANKS THIN CIRCLE", "BLANKS COLOR ONLY", "BLANKS TINTED DISC", "BLANKS TINTED TILE"}, *const thick[5] = {"MARK THICKNESS AUTO", "MARK THICKNESS 1", "MARK THICKNESS 2", "MARK THICKNESS 3", "MARK THICKNESS 4"};
#else
  };
#endif
u8 mode_try(u8 m) { u8 ok;
#ifdef FONTLOAD
  if (!fonts_for(m)) return 0;
#endif
  ok = vid_set(m); if (!ok) return 0; in_screen(vid.l->w, vid.l->h); show_all(); return 1; }
static void newmode(void) { u8 m, n = 0, id[8], k, old = vid.mode; for (m = 0; m < NMODES; m++) if (vid.modes >> m & 1) { id[n] = m; mitem[n++] = modes[m]; } for (k = 0; k + 1 < n && id[k] != old; k++) ; k = menu("SCREEN", n, k); if (k >= 254 || id[k] == old) return; m = id[k];
  if (!mode_try(m)) { mode_try(old); say("THE CARD REFUSES THAT", 2); return; } limit = 15 * 60; mitem[0] = "NO"; mitem[1] = "YES"; k = side == P_TITLE; if (k) side = P_HIST; m = menu("KEEP THIS SCREEN?", 2, 1); limit = 0; if (k) side = P_TITLE; if (m != 1) mode_try(old); opt.mode = vid.mode; opt_save(); }
#ifdef BIGMODES
static u8 big(void) { return vid.mode >= M_S640; }
#else
#define big() 0
#endif
#ifndef BIGMODES
static void tiles(void) { u8 k = 0; for (;;) { mitem[0] = opt.lower ? "BLANKS LOWER CASE (e)" : "BLANKS UPPER CASE (E)"; mitem[1] = "BACK"; k = menu("TILES", 2, k); if (k) return; opt.lower ^= 1; show_all(); opt_save(); } }
#else
static void tiles(void) { u8 k = 0, n; for (;;) { n = 0; if (big()) { mitem[n++] = opt.raised ? "TILES RAISED" : "TILES FLAT"; mitem[n++] = marks[opt.mark]; if (opt.mark < 2) mitem[n++] = thick[opt.line]; mitem[n++] = opt.plain ? "PREMIUMS PLAIN" : "PREMIUMS FILLED"; } mitem[n++] = (big() ? !opt.upper : opt.lower) ? "BLANKS LOWER CASE (e)" : "BLANKS UPPER CASE (E)"; mitem[n++] = "BACK"; if (k >= n) k = n - 1; k = menu("TILES", n, k); if (k >= n - 1) return; if (!big()) opt.lower ^= 1; else { u8 j = opt.mark < 2 ? k : k < 2 ? k : k + 1; if (j == 0) opt.raised ^= 1; else if (j == 1) opt.mark = opt.mark == 4 ? 0 : opt.mark + 1; else if (j == 2) opt.line = opt.line == 4 ? 0 : opt.line + 1; else if (j == 3) opt.plain ^= 1; else opt.upper ^= 1; } show_all(); opt_save(); } }
#endif
/* how long a turn is simulated before it waits to be told to go on */
#if defined LAZY || defined N64UI       /* a sample takes long here: no time limit, but so many samples for each of the plays, and as many again each time more is asked for */
static const char *const simnames[5] = {"SIM 10 ITERS EACH", "SIM 20 ITERS EACH", "SIM 50 ITERS EACH", "SIM 100 ITERS EACH", "SIM WITHOUT END"}; static const u16 simtimes[5] = {0, 0, 0, 0, 0}; static const u8 simeach[5] = {10, 20, 50, 100, 0};
#else
static const char *const simnames[5] = {"SIM 1 MINUTE", "SIM 5 MINUTES", "SIM WITHOUT END", "SIM 15 SECONDS", "SIM 30 SECONDS"}; static const u16 simtimes[5] = {3600, 18000, 0, 900, 1800}; static const u8 simeach[5] = {0, 0, 0, 0, 0};
#endif
u16 simto; u8 simrounds = 1;    /* samples to stop at, 0 none; in the summary, how many times every turn is to have its number */
/* the samples a turn with a plays stops at after n, 0 for no such limit; and how many plays turn i has: the best, and the one made */
u16 simnext(u16 n, u8 a) { u16 k = (u16)simeach[opt.simtime] * a; if (!k) return 0; k *= n / k + 1; return k > SIMMAX ? SIMMAX : k; }
u8 simarms(u8 i) { const Best *b = best_of(i); u8 k; for (k = 0; k < b->n; k++) if (same_play(&b->p[k], &G.t[i].p)) return b->n; return b->n + 1; }
u16 simwant(u8 i) { u32 k = (u32)simrounds * simeach[opt.simtime] * simarms(i); return k > SIMMAX ? SIMMAX : (u16)k; }
u16 had[(MAXTURNS + 1) / 2]; u8 hadplies, passed; static u16 simfrom; static u8 simnew;       /* simnew: there are figures that are not in the file */
u16 simroom(void) { return simtimes[opt.simtime]; }
u16 simat;       /* simgone() as the bar shows it: read once for a drawing */
u16 simgone(void) { return (u16)(v_ticks() - simfrom); }
static void sims_keep(void) { if (simnew && !slow_disk) { sims_save(); simnew = 0; } }
/* turn i has had t more */
static u8 sumside;      /* watching: whose summary it is, which is whose turns had[] counts */
static void hasgot(u8 i, u16 t) { u16 *h = &had[i >> 1]; if (watching && whose(i) != sumside) return; if (hadplies != plies) { memset(had, 0, sizeof had); hadplies = plies; } if (simdone || sim.n >= SIMMAX) *h = 0xFFFF; else if (*h != 0xFFFF) { *h = (u16)(0xFFF0u - *h) < t ? 0xFFF0 : *h + t; } }
#ifdef N64UI
#define OPT_(t) mitem[n++] = t;
static void display(void) { static const char *const tvs[3] = {"SCREEN AS THE WII'S MENU", "SCREEN 16:9", "SCREEN 4:3"}; u8 k = 0, n; for (;;) { n = 0; OPT_(opt.light ? "COLORS LIGHT" : "COLORS DARK") OPT_(opt.nolabels ? "PREMIUM LABELS OFF" : "PREMIUM LABELS ON") OPT_(opt.nopoints ? "POINTS ON TILES OFF" : "POINTS ON TILES ON") OPT_(opt.flat ? "TILES AND RACK FLAT" : "TILES AND RACK 3D") OPT_(opt.still ? "CAMERA STILL" : "CAMERA MOVES") OPT_(opt.steady ? "PICTURE STEADY" : "PICTURE SHARP") OPT_(tvs[opt.mode]) OPT_("BACK") k = menu("DISPLAY", n, k);
    if (k == 0) opt.light ^= 1; else if (k == 1) opt.nolabels ^= 1; else if (k == 2) opt.nopoints ^= 1; else if (k == 3) opt.flat ^= 1; else if (k == 4) opt.still ^= 1; else if (k == 5) { extern void vid_steady(u8 on); vid_steady(opt.steady ^= 1); } else if (k == 6) { opt.mode = opt.mode == 2 ? 0 : opt.mode + 1; mode_try(0); } else return; if (k < 4) show_all(); opt_save(); } }
static const char *const helds[3] = {"REMOTE EITHER WAY", "REMOTE POINTS", "REMOTE SIDEWAYS"};
static void options(void) { u8 k = 0, n; const char *keep[14]; u8 i, was = msel; for (i = 0; i < 14; i++) keep[i] = mitem[i];
  for (;;) { n = 0; OPT_("DISPLAY") OPT_("TILES") OPT_(opt.vowels ? "RACK VOWELS FIRST" : "RACK A TO Z") OPT_(opt.styled ? "PLAYS STYLED" : "PLAYS WITH BRACKETS") OPT_(plnames[plies - 1]) OPT_(simnames[opt.simtime]) OPT_(opt.sharp & O_NOSHOW ? "SHOW SIM PLAYS OFF" : "SHOW SIM PLAYS ON") OPT_(opt.think ? "SHOW THOUGHTS ON" : "SHOW THOUGHTS OFF") OPT_(helds[opt.held]) OPT_("BACK") k = menu("OPTIONS", n, k);
    if (k == 0) display(); else if (k == 1) tiles(); else if (k == 2) { opt.vowels ^= 1; arrange(); } else if (k == 3) opt.styled ^= 1; else if (k == 4) plies = plies == MAXPLIES ? 1 : plies + 1; else if (k == 5) { opt.simtime = opt.simtime == 4 ? 0 : opt.simtime + 1; passed = 0; } else if (k == 6) { opt.sharp ^= O_NOSHOW; simlook = 0; } else if (k == 7) opt.think ^= 1; else if (k == 8) opt.held = opt.held == 2 ? 0 : opt.held + 1; else break; opt_save(); } for (i = 0; i < 14; i++) mitem[i] = keep[i]; msel = was; }
#else
static void options(void) { u8 k = 0, n; const char *keep[14]; u8 i, was = msel; for (i = 0; i < 14; i++) keep[i] = mitem[i];
  for (;;) { mitem[0] = opt.light ? "COLORS LIGHT" : "COLORS DARK"; mitem[1] = opt.nolabels ? "PREMIUM LABELS OFF" : "PREMIUM LABELS ON"; mitem[2] = opt.nopoints ? "POINTS ON TILES OFF" : "POINTS ON TILES ON"; mitem[3] = opt.vowels ? "RACK VOWELS FIRST" : "RACK A TO Z"; mitem[4] = plnames[plies - 1]; mitem[5] = simnames[opt.simtime]; mitem[6] = "TILES"; mitem[7] = "SCREEN"; n = 8; if (big()) mitem[n++] = SHARP ? "ANTIALIASING OFF" : "ANTIALIASING ON";
#ifndef NOWEIGHTS
    if (HASWEIGHTS) mitem[n++] = opt.styled ? "PLAYS STYLED" : "PLAYS WITH BRACKETS";
#endif
    mitem[n++] = "BACK";
#ifdef SIMSHOW                  /* a line of its own under how long: the others are counted without it */
    for (i = n; i > 6; i--) mitem[i] = mitem[i - 1]; mitem[6] = opt.sharp & O_NOSHOW ? "SHOW SIM PLAYS OFF" : "SHOW SIM PLAYS ON"; k = menu("OPTIONS", n + 1, k); if (k == 6) { opt.sharp ^= O_NOSHOW; simlook = 0; opt_save(); continue; } i = k > 6; k -= i;
#else
    k = menu("OPTIONS", n, k);
#endif
    if (k == 0) opt.light ^= 1; else if (k == 1) opt.nolabels ^= 1; else if (k == 2) opt.nopoints ^= 1; else if (k == 3) { opt.vowels ^= 1; arrange(); } else if (k == 4) plies = plies == MAXPLIES ? 1 : plies + 1; else if (k == 5) { opt.simtime = opt.simtime == 4 ? 0 : opt.simtime + 1; passed = 0; } else if (k == 6) tiles(); else if (k == 7) newmode(); else if (k == 8 && big()) opt.sharp ^= 1; else if (HASWEIGHTS && k == n - 2) opt.styled ^= 1; else break; if (k < 3 || (k == 8 && big())) show_all(); opt_save();
#ifdef SIMSHOW
    k += i;
#endif
  } for (i = 0; i < 14; i++) mitem[i] = keep[i]; msel = was; }
#endif
#ifdef HEATMAP
/* the heat map's page, over the review. The simulation goes on behind it, and the board shows each choice at once. As in MAGPIEdx, choosing a turn or bingos shows the map */
static void heatmenu(void) { static char pl[16]; u8 k = 0, n; for (;;) { n = sim.n && sim.turn == at ? sim.plies : plies; s_start(); s_str("PLY "); s_num((opt.heatply < n ? opt.heatply : n - 1) + 1, 0); s_str(" OF "); s_num(n, 0); { u8 i; for (i = 0; i < 15 && line[i]; i++) pl[i] = line[i]; pl[i] = 0; }
    mitem[0] = opt.noheat ? "HEAT MAP OFF" : "HEAT MAP ON"; mitem[1] = pl; mitem[2] = opt.heatseven ? "BINGOS ONLY" : "ALL PLAYS"; mitem[3] = "BACK"; k = menu(heat_title, 4, k); if (k > 2) return;
    if (k == 0) opt.noheat ^= 1; else { opt.noheat = 0; if (k == 1) opt.heatply = opt.heatply + 1 < n ? opt.heatply + 1 : 0; else opt.heatseven ^= 1; } opt_save(); } }
#endif
static void paused(void) { u8 r = running, was = side; Event e; clock_run(); running = 0; side = P_PAUSE; modal++; do wait_event(&e); while (e.type != IN_DOWN && !(e.type == IN_KEY && (e.key == KEY_ENTER || e.key == KEY_ESC || e.key == 'p' || e.key == ' '))); modal--; side = was; before = v_ticks(); running = r; }
#ifdef N64UI
#include "../wii/hw.h"
#include "../wii/ios.h"
#include "../wii/bt.h"
extern u8 rem_low(void);
/* the console is to go off, or back: what is worth keeping is written first */
static void sims_keep(void);
static void off_now(void) { if (side != P_TITLE && !G.over && inhouse < 2) { clock_run(); tosave = 1; save_now(); } else if (tosave) save_now(); if (simnew) sims_keep(); opt_save(); bt_stop(); sys_leave(want_off == 1); }
static void house(void) { const char *keep[14]; u8 i, k = 0, s = msel, was = side; for (i = 0; i < 14; i++) keep[i] = mitem[i]; clock_run(); drag.on = 0; drag.target = drag.caret = 255; inhouse = 1; if (rem_low()) say("THE REMOTE'S BATTERY IS LOW", 2);
  for (;;) { mitem[0] = "GO ON"; mitem[1] = helds[opt.held]; mitem[2] = "LEAVE MAGPIE"; if (was == P_TITLE) side = P_HIST; k = menu("HOME", 3, k); side = was; if (k != 1) break; opt.held = opt.held == 2 ? 0 : opt.held + 1; opt_save(); } inhouse = 0; if (k == 2) leave = 2; for (i = 0; i < 14; i++) mitem[i] = keep[i]; msel = s; if (rem_low()) say("", 3); }
u8 own(Event *e) { u8 r = running; if (e->key == KEY_GONE) off_now(); if (inhouse) { if (e->key == KEY_LOST) return 1; e->key = KEY_ESC; return 0; } if (e->key == KEY_HOUSE) { clock_run(); running = 0; house(); before = v_ticks(); running = r; return 1; } if (r && side == P_HIST) { say("THE REMOTE IS GONE", 2); paused(); say("", 3); } return 1; }
#endif
/* ---- the person's turn: keys ---- */
static void ask_blank(void) { u8 b = has(0), t; if (b == 255) return; t = letter_wanted(); if (t) { put_tile(cur, t | BLANK, b); advance(); } preview(); }
static void tracker(void) { Event e; side = P_UNSEEN; modal++; do wait_event(&e); while (e.type != IN_KEY && e.type != IN_DOWN); modal--; side = P_HIST; }
/* the last four lines of every menu during and after a game */
#ifdef N64UI                    /* a console is left by its switch */
#define NENDS 3
#else
#define NENDS 4
#endif
static const char *const ends[4] = {"OPTIONS", "KEYS", "NEW GAME", "LEAVE MAGPIE"};
static void ending(u8 k) { if (k == 0) options(); else if (k == 1) keylist(); else if (k == 2) newgame(); else if (k == 3 && sure("LEAVE MAGPIE?")) leave = 2; }
#ifdef N64UI
static u8 game_menu(void) { u8 m; static const char *const it[] = {"PLAY THE MOVE", "EXCHANGE", "PASS", "LOOK BACK", "UNSEEN TILES", "MIX RACK", "SORT RACK", "OPTIONS", "KEYS", "PAUSE", "NEW GAME"}; for (m = 0; m < 11; m++) mitem[m] = it[m]; m = menu("MENU", 11, np ? 0 : 1);
  switch (m) { case 0: return commit(); case 1: return choose_exchange(); case 2: if (sure("PASS?")) return pass(); break; case 3: if (G.n) look_at(G.n - 1); break; case 4: tracker(); break; case 5: mix(); break; case 6: arrange(); break; case 7: options(); break; case 8: keylist(); break; case 9: paused(); break; case 10: newgame(); } return 0; }
#else
static u8 game_menu(void) { u8 m; static const char *const it[] = {"PLAY THE MOVE", "EXCHANGE", "PASS", "UNSEEN TILES", "MIX RACK", "SORT RACK", "OPTIONS", "KEYS", "PAUSE", "NEW GAME", "LEAVE MAGPIE"}; for (m = 0; m < 11; m++) mitem[m] = it[m]; m = menu("MENU", 11, np || bn ? 0 : 1);
  switch (m) { case 0: return commit(); case 1: return choose_exchange(); case 2: if (sure("PASS?")) return pass(); break; case 3: tracker(); break; case 4: mix(); break; case 5: arrange(); break; case 6: options(); break; case 7: keylist(); break; case 8: paused(); break; case 9: newgame(); break; case 10: if (sure("LEAVE MAGPIE?")) leave = 2; } return 0; }
#endif
static void step(u8 key) { u8 i = cur, d = key == KEY_LEFT ? 255 : key == KEY_RIGHT ? 1 : key == KEY_UP ? 240 : 16; if (bn) { bn = 0; box[0] = 0; take_all(); } if (!tarrow) { tarrow = 1; if (!open_(cur)) { 
#ifdef N64UI
    cur_near();
#else
    for (i = 0; i < 240 && (beyond(i) || !open_(i)); i++) ; cur = i;
#endif
  } return; } do i += d; while (!beyond(i) && !open_(i)); if (!beyond(i)) cur = i; }
#ifdef N64UI
/* the rack's tile s to the arrow's square, or back if it is laid. go: the next tile is held after it */
static void lay(u8 s, u8 go) { u8 k; if (slot[s] == 255) return; if (used[s]) { for (k = 0; k < np && pslot[k] != s; k++) ; cur = psq[k]; if (!tarrow) tarrow = 1; take(k); preview(); return; }
  if (!tarrow || !open_(cur)) { tarrow = 0; step(KEY_RIGHT); if (!open_(cur)) return; } drop_tile(s, cur); held = 255; if (go) { for (k = 0; k < 7; k++, s = (u8)((s + 1) % 7)) if (slot[s] != 255 && !used[s]) { held = s; break; } } }
#endif
static u8 on_key(const Event *e) { u8 k = e->key, c = (e->mods & MOD_CTRL) != 0; 
  if (c || k == KEY_PGUP || k == KEY_PGDN) { u8 v = viewn == 255 ? G.n : viewn; switch (k) { case 'j': mix(); return 0; case 'k': arrange(); return 0; case 'p': paused(); return 0; case KEY_ENTER: break; case KEY_LEFT: case KEY_RIGHT: if (held == 255) held = 0; if (k == KEY_LEFT ? held > 0 : held < 6) swap_slots(held, k == KEY_LEFT ? held - 1 : held + 1); return 0;
      case ',': options(); return 0; case 'f': if (e->mods & MOD_SHIFT) v = G.n; else if (v < G.n) v++; look_at(v); return 0; case KEY_PGDN: if (v < G.n) v++; look_at(v); return 0; case KEY_END: look_at(G.n); return 0; case 'b': if (e->mods & MOD_SHIFT) v = 0; else if (v) v--; look_at(v); return 0; case KEY_PGUP: if (v) v--; look_at(v); return 0; case KEY_HOME: look_at(0); return 0; default: return 0; } }
#ifdef N64UI
  { u8 i, s; if (k == KEY_PREV || k == KEY_NEXT) { if (viewn != 255) look_at(k == KEY_PREV ? viewn ? viewn - 1 : 0 : viewn + 1); return 0; }
    if (viewn == 255) switch (k) { case KEY_UNSEEN: tracker(); return 0; case KEY_CLEAR: clear_all(); return 0;
      case KEY_LEFT: case KEY_RIGHT: if (held == 255) break; for (i = 0, s = held; i < 7; i++) { s = (u8)((s + (k == KEY_LEFT ? 6 : 1)) % 7); if (slot[s] != 255 && !used[s]) break; } held = s; return 0;
      case KEY_UP: case KEY_DOWN: held = 255; break;
      case KEY_ESC: if (held != 255) held = 255; else if (np) { cur = psq[np - 1]; take(np - 1); if (!tarrow) tarrow = 1; preview(); } return 0;
      case KEY_LAY: if (held == 255 || used[held] || slot[held] == 255) { for (i = 0; i < 7 && (used[i] || slot[i] == 255); i++) ; held = i < 7 ? i : 255; return 0; } lay(held, 1); return 0;
      default: if (k >= KEY_SLOT && k < KEY_SLOT + 7) { lay(k - KEY_SLOT, 0); return 0; } }
    if (k == KEY_UP || k == KEY_DOWN || k == KEY_LEFT || k == KEY_RIGHT) { if (viewn != 255) look_at(G.n); step(k); return 0; } }
#endif
  if (e->mods & MOD_ALT) return 0; if (k == KEY_F10) { if (viewn != 255) look_at(G.n); return game_menu(); } if (viewn != 255) { look_at(G.n); if (k == KEY_ESC || k == KEY_ENTER) return 0; }
  switch (k) { case KEY_ENTER: return commit(); case KEY_ESC: clear_all(); return 0; case KEY_TAB: if (bn) clear_all(); if (tarrow) tarrow = 3 - tarrow; else step(KEY_TAB); return 0;
    case KEY_DOWN: if (np) { clear_all(); return 0; } case KEY_UP: case KEY_LEFT: case KEY_RIGHT: if (!np) step(k); return 0;
    case KEY_BACK: if (bn) { box[--bn] = 0; box_say(box_read()); } else if (np) { cur = psq[np - 1]; take(np - 1); if (!tarrow) tarrow = 1; preview(); } else if (tarrow) { u8 i = cur, d = tarrow == 2 ? 16 : 1; for (;;) { if (d == 16 ? i < 16 : !(i & 15)) return 0; i -= d; if (open_(i)) { cur = i; return 0; } } } return 0;
    case ' ': if (tarrow) { u8 o = cur; u8 a = tarrow; advance(); if (!tarrow) { tarrow = a; cur = o; } } else if (bn) box_key(' '); return 0; }
  held = 255; if (tarrow) { if (k == '?') ask_blank(); else if (k >= 'a' && k <= 'z') type_letter(k - 96, e->mods & MOD_SHIFT); return 0; }
  if (k >= 'a' && k <= 'z') { if (np && !bn) return 0; box_key(e->mods & MOD_SHIFT ? k : k - 32); } else if ((k >= '0' && k <= '9') || k == '.' || k == '(' || k == ')' || k == '?') { if (np && !bn) return 0; box_key(k); } return 0; }
/* ---- and the mouse ---- */
static u8 downs, downq; static s16 dx0, dy0, gx, gy;
static void tap_square(u8 i) { u8 k; if (let[0][i]) return; k = laid_at(i); if (bn) { bn = 0; box[0] = 0; } if (k != 255) { take(k); preview(); return; } if (held != 255) { drop_tile(held, i); return; } if (tarrow && cur == i) { tarrow = 3 - tarrow; return; } cur = i; if (!tarrow) tarrow = 1; }
static void drag_to(s16 x, s16 y) { s16 m; drag.x = x - gx; drag.y = y - gy; drag.target = drag.caret = 255; m = hit_square(x, y); if (m != 255) { if (!let[0][m] && (laid_at((u8)m) == 255)) drag.target = (u8)m; return; } if (hit_slot(x, y) != 255 && drag.slot != 255) drag.caret = rack_gap(drag.x + vid.l->tw / 2, drag.slot); else if (hit_slot(x, y) != 255) drag.target = 254; }
static void on_mouse(const Event *e) { u8 k, s, q; const Layout *l = vid.l; if (e->type == IN_DOWN) { if (viewn != 255) { look_at(G.n); downs = downq = 255; dx0 = -1; return; } dx0 = e->x; dy0 = e->y; downs = hit_slot(e->x, e->y); downq = hit_square(e->x, e->y); if (downs != 255 && (slot[downs] == 255 || used[downs])) downs = 254; return; }
  if (dx0 < 0) return;
  if (e->type == IN_MOVE) { if (drag.on) { drag_to(e->x, e->y); return; } { s16 a = e->x - dx0, b = e->y - dy0, w = l->w == 320 ? 3 : 5, h = l->h == 200 ? 2 : l->h < 400 ? 4 : 5; if (a < 0) a = -a; if (b < 0) b = -b; if (a < w && b < h) return; } 
    k = downq == 255 ? 255 : laid_at(downq); if (downs < 7) { drag.on = 1; drag.slot = downs; drag.sq = 255; drag.tile = slot[downs]; } else if (k != 255) { drag.on = 1; drag.slot = 255; drag.sq = downq; drag.tile = ptile[k]; } else { dx0 = -1; return; } held = 255; if (bn) { bn = 0; box[0] = 0; } gx = l->tw / 2; gy = l->th / 2; drag_to(e->x, e->y); return; }
  /* the button is up */
  dx0 = -1; if (drag.on) { drag_to(e->x, e->y); drag.on = 0; if (drag.slot != 255) { if (drag.target < 240) drop_tile(drag.slot, drag.target); else if (drag.caret != 255) slot_to(drag.slot, drag.caret); } else { k = laid_at(drag.sq); if (drag.target < 240) { psq[k] = drag.target; preview(); } else if (drag.target == 254) { take(k); preview(); } } drag.target = drag.caret = 255; return; }
  s = hit_slot(e->x, e->y); q = hit_square(e->x, e->y); if (s < 7 && s == downs) { held = held == s ? 255 : s; return; } if (q != 255 && q == downq) tap_square(q); }
/* returns 1 with the play in pv, 0 when the game is left */
static u8 person(void) { Event e; clear_all(); myturn = 1; dx0 = -1; say(G.n ? "YOUR TURN" : "YOU START", 1); for (;;) { u8 r = 0; wait_event(&e); if (leave) break; if (drag.on) { if (e.type == IN_KEY && e.key == KEY_ESC) { drag.on = 0; drag.target = drag.caret = 255; dx0 = -1; continue; } if (e.type == IN_KEY) continue; }
    if (e.type == IN_ITEM) { if (e.key == 254) tracker(); else look_at(e.key); } else if (e.type == IN_KEY) r = on_key(&e); else on_mouse(&e); if (r && !leave) { myturn = 0; tarrow = 0; bn = 0; box[0] = 0; held = 255; rmark = 0; return 1; } }
  if (viewn != 255) look_at(G.n); clear_all(); myturn = 0; return 0; }
#include "watch.h"
/* ---- MAGPIE's turn ---- */
static void thinks(void) { says(who_is(G.turn), " IS THINKING", 3); show(); }
static u8 blank_letters(void) {
#if LOWTIME
  s16 l = G.left[G.turn]; u8 low = LOWTIME; if (!running || (!rk[0] && (inbag || !orack[0]))) return 0; if (rk[0] > 1) low += low >> 1; if (l < low) return 1; l -= low; if (l < low) return 4; l -= low; return l < low ? 8 : 0;
#else
  return 0;
#endif
  }
#ifdef LIMITS
/* The target ends a search by an interrupt once it has had its time: limit_on() in 60ths of a second, limit_off() tells whether it had to. With clocks each search takes an eighth
   of what is left at most, an endgame a quarter, so that there is always something left for the next */
volatile u8 cutplay;
static u16 allowed_(s16 most, u8 part) { s16 l = G.left[G.turn]; if (!running) return (u16)most * 60U; if (l < 8) return 6; l = l > 1000 ? 995 : l - 5; l = l * (60 / part); return (u16)(l > most * 60 ? most * 60 : l); }
static void magpie(void) { static Play p; thinks(); wanted = 1; blanks = blanktry = rk[0] > 1 ? TWOBLANK : 0; endlim = 0; bagtry = bagdone = 0;
  if (!inbag) { endlim = ENDPLAY; endtry = endtry_play = MAXTOP < 16 ? MAXTOP : 16; blanks = blanktry = 0; limit_on(allowed_(ENDMOST, 4)); endgame(0, endlim); endlim = endused; } else { limit_on(allowed_(MOVEMOST, 8)); generate(); }
  cutplay = limit_off(); blanks = 0; p = top[0]; if (watching) { clock_run(); running = 0; stand(); if (leave) return; } game_commit(&p); clock_run(); running = 0; }
#else
#include "brain.h"
/* Meanwhile (brain_tick): the clock, what moves on the screen, a line about the thinking four times a second, and those of the person's buttons that can be allowed while the engine's board is in use: nothing here may call it */
static u32 waitms(void) { extern u32 now_ms(void); return now_ms(); }
static void thinkline(void) { static u16 t; u16 n = v_ticks(); const Thought *q = &thought; if ((u16)(n - t) < 15) return; t = n; s_start(); if (q->what == T_SIM) { s_str("SIMMING. "); s_count((u16)q->n); s_str(" ITERS"); } else if (q->what == T_PEG) { s_str("PRE-ENDGAME, STEP "); s_num(q->depth + 1, 0); } else if (q->what == T_END) { s_str("ENDGAME, "); s_num(q->depth, 0); s_str(" PLIES"); } else { s_str(who_is(G.turn)); s_str(" IS THINKING"); }
  if (watching && hold) { s_start(); s_str("PAUSES AFTER THIS PLAY"); } say(line, 3); if (!opt.think && q->budget) { read_of = 1000; read_at = q->used >= q->budget ? 1000 : (u16)(q->used * 1000ull / q->budget); } else read_of = 0; show(); }
static void brainui(void) { Event e; think_tick(); if (leave) { brain_halt = 1; return; } while (in_get(&e)) { u8 k; if (e.type == IN_DOWN) { onpanel(&e); if (side == P_UNSEEN && e.type != IN_KEY) { e.type = IN_KEY; e.key = KEY_ESC; } else if (e.type == IN_ITEM && e.key == 254) { e.type = IN_KEY; e.key = KEY_UNSEEN; } } k = e.key; if (e.type != IN_KEY) continue; if (k >= KEY_HOUSE && k <= KEY_GONE) { u32 t = waitms(); side = P_HIST; thinking = 0; read_of = 0; own(&e); thinking = 1; if (leave) brain_halt = 1; brain_lost(waitms() - t); show(); continue; } if (k == 'j') mix(); else if (k == KEY_UNSEEN) side = side == P_UNSEEN ? P_HIST : P_UNSEEN; else if (k == KEY_ESC) side = P_HIST; else if (k == ' ' && watching) hold ^= 1;
    else if (k == KEY_F10) { static const char *const it[4] = {"PLAY NOW", "GO ON", "OPTIONS", "NEW GAME"}; u8 i, r = running, m = 0; u32 t = waitms(); clock_run(); running = 0; side = P_HIST; thinking = 0; read_of = 0; for (;;) { for (i = 0; i < 4; i++) mitem[i] = it[i]; m = menu("MENU", 4, m); if (m != 2) break; options(); } if (m == 0) brain_halt = 1; if (m == 3) newgame(); if (leave) brain_halt = 1; thinking = 1; before = v_ticks(); running = r; brain_lost(waitms() - t); }
    show(); }
  thinkline(); }
static void magpie(void) { static Play p; u8 lv = watching && G.turn ? opt.level2 : opt.level; s16 l = G.left[G.turn]; u8 s = BAGTIME; blanks = 0; endlim = 0; bagtry = bagdone = 0;
  if (lv < 2) { Ask a; a.how = lv ? B_SIM : B_FULL; a.plies = 2; a.arms = 15; a.left = !running ? -1 : l > 0 ? (s32)l * 1000 - G.frac[G.turn] * 1000 / hz : 0; a.lead = G.score[G.turn] - G.score[1 - G.turn]; thinks(); thinking = 1; brain_tick = brainui; brain(&a); thinking = 0; read_of = 0; if (side == P_UNSEEN) side = P_HIST; say("", 3); if (leave) return; }
  else { nseed = rnd(256); nseed |= rnd(256) << 8; nerf = lv - 2; wanted = 1; if (running && l < 3 * BAGTIME) s = (u8)(l < 0 ? 0 : l / 3); if (!nerf && !inbag) { endlim = ENDPLAY; endtry = endtry_play = 16; endticks = l < 8 && running ? 0 : 600; if (running && l < 8) endlim = 0; } if (endlim) { thinks(); endgame(0, endlim); endlim = endused; endticks = 0; } else if (!nerf && inbag == 1 && (!running || l >= PEGTIME)) { thinks(); bagtry = BAGPLAYS; bagdone = onebag(bagtry, G.turn, G.score[G.turn] - G.score[1 - G.turn], (u16)s * 60, 0); } else generate(); nerf = 0; }
  p = top[0]; clock_run(); running = 0; if (watching) { stand(); if (leave) return; } game_commit(&p); }
#endif

/* ---- looking back ---- */
static u8 analyze(u8 n, COUNT budget) { u8 i; Best *b;
#ifdef FEWBEST
  best_claim(n);
#endif
  b = best_of(n); endtry = MAXTOP; endrev = budget;
#ifdef LIMITS
  { u8 z = 0; for (i = 0; i < 7; i++) if (!G.t[n].rack[i]) z++; blanks = z > 1 ? TWOBLANK : 0; } cutkeys = 1; simcut = 0; game_analyze(n, NBEST); i = simcut; blanks = 0; cutkeys = simcut = 0; if (i) { G.t[n].rank = 0; return 0; }        /* Esc ends it */
#else
  game_analyze(n, NBEST);
#endif
  b->n = ntop; for (i = 0; i < ntop; i++) b->p[i] = top[i]; best_keep(n); judge_static(n); return 1; }
#ifdef SIMSHOW                  /* chosen while a turn is simulated: the play is seen first */
#define SIMLOOK simlook = simming ? v_ticks() | 1 : 0;
#else
#define SIMLOOK
#endif
static void show_play(void) { static Play n; n = best ? best_of(at)->p[best - 1] : G.t[at].p; hl = &n; SIMLOOK }
/* up or down the list as it stands */
static void listmove(s8 d) { u8 i, n = best_of(at)->n; order(); for (i = 0; best && i < n && ord[i] != best; i++) ; if (best) i++; if (d > 0 ? i < n : i > 0) { i += d; best = i ? ord[i - 1] : 0; show_play(); } }
static void show_turn(void) { static u8 r[27]; if (ALLSIDES) you = whose(at); hl = 0; game_goto(at); see(); best = 0; unpack_rack(&G.t[at], r); rack_show(r); if (G.t[at].rank && (sim.turn != at || !sim.arms || sim.plies != plies)) { judge_load(at); if (!sim.n) sim.arms = 0; } show_play(); }
static void sim_end(void) { if (simming && whose(at) == you && G.j[at].how != J_SOLVED) hasgot(at, simgone()); simming = 0; }
static u16 simshown; static u8 sim_piece(void) { u8 i; u16 t0 = v_ticks(); if (!simming) return 0; cutkeys = 255; simcut = 0; simdone = 0; for (i = 0; i < SIMPIECE && (!i || (u16)(v_ticks() - t0) < 2); i++) if (sim.n >= SIMMAX || !sim_step()) { if (!simcut) { simdone = 1; sim_end(); say(sim.n ? "" : "NOTHING TO SIMULATE", 3); } break; } cutkeys = 0; simcut = 0; judge_save(); judge_other(); simnew = 1; simat = simgone(); if (simming && (simroom() ? simgone() >= simroom() : simto && sim.n >= simto)) { sim_end(); say("", 3); } if (!simming) sims_keep(); return 1; }        /* judge_save: the grade goes along with the figures */
static void sim_stop(void) { if (simming || sim.n) { judge_save(); judge_other(); } if (simming) { simdone = 0; sim_end(); sims_keep(); } say("", 3); }
static void sim_go(void) { if (!G.t[at].rank) return; if (!sim.arms || sim.turn != at || sim.plies != plies) judge_load(at); simming = 1;
#ifdef SIMSHOW
  simlook = 0;
#endif
  simto = simnext(sim.n, sim.arms); simfrom = simshown = v_ticks(); simat = 0; say("SIMMING.", 1); }
static void review(u8 from) { Event e; u8 me = you; at = from; side = P_MOVES;
#ifdef HEATMAP
  heat_look = 1;
#endif
  show_turn(); say("", 3); idle = sim_piece;
  for (;;) { u8 k, c, to = at; wait_event(&e); if (leave) break; if (e.type == IN_ITEM) { if (e.key <= best_of(at)->n) { best = e.key; show_play(); } continue; } if (e.type != IN_KEY) continue; k = e.key; c = (e.mods & MOD_CTRL) != 0; if (k == KEY_ESC) break;
#ifdef N64UI
    if (k == KEY_PREV) k = KEY_LEFT; else if (k == KEY_NEXT) k = KEY_RIGHT;
#endif
    if (k == KEY_LEFT || k == KEY_PGUP || (c && k == 'b')) to = c && (e.mods & MOD_SHIFT) ? 0 : at ? at - 1 : 0; else if (k == KEY_RIGHT || k == KEY_PGDN || (c && k == 'f')) to = c && (e.mods & MOD_SHIFT) ? G.n - 1 : at + 1 < G.n ? at + 1 : at; else if (k == KEY_HOME) to = 0; else if (k == KEY_END) to = G.n - 1;
    if (to != at) { sim_stop(); at = to; show_turn(); } else if (k == KEY_DOWN && G.t[at].rank) listmove(1); else if (k == KEY_UP && best) listmove(-1); else if ((k == KEY_ENTER || (c && k == 'm')) && !G.t[at].rank) { say("ANALYZING", 3); show(); analyze(at, ENDREVIEW); show_turn(); say("", 3); } else if (c && k == 'm') { if (simming) { sim_stop(); show_play(); } else sim_go(); }
    else if (c && k == 'e') { if (G.t[at].bag) say("ONLY WITH AN EMPTY BAG", 3); else { sim_stop(); say("SOLVING THE ENDGAME", 3); show(); analyze(at, ENDDEEP); show_turn(); s_start(); if (sizeof(COUNT) > 1 && endused > 9999) { s_num(endused / 10, 0); s_ch('0' + endused % 10); } else s_num(endused, 0); s_str(" SEARCHES"); say(line, 1); } } else if (k == KEY_F10 || (c && k == ',')) options();
#ifdef HEATMAP
    else if (c && k == 'h') { heatmenu(); }
#endif
  }
#ifdef HEATMAP
  heat_look = 0;
#endif
  sim_stop(); you = me; idle = 0; hl = 0; game_goto(G.n); side = P_SUM; see(); rack_show(G.rack[you]); }
/* the summary: after a second of quiet the person's turns are simulated, five seconds at a go (or so many samples), the one that has had the least first. When all have had it, CTRL+M gives them as much again */
#ifdef LAZY
#define KEEP_SIMS
#else
#define KEEP_SIMS sims_keep();
#endif
u8 summing = 255;       /* the turn at work */
static u8 least_had(void) { u8 i, b; u16 r = simroom(); if (simeach[opt.simtime]) { for (b = 255, i = 0; i < G.n; i++) if (whose(i) == you && G.t[i].rank && G.j[i].how != J_SOLVED && had[i >> 1] != 0xFFFF && G.j[i].n < simwant(i) && (b == 255 || G.j[i].n < G.j[b].n)) b = i; return b; } if (hadplies != plies) { memset(had, 0, sizeof had); hadplies = plies; passed = 0; } for (;;) { b = 255; for (i = 0; i < G.n; i++) if (whose(i) == you && G.t[i].rank && G.j[i].how != J_SOLVED && had[i >> 1] != 0xFFFF && (!r || had[i >> 1] < r) && (b == 255 || had[i >> 1] < had[b >> 1])) b = i; if (r || b == 255 || had[b >> 1] < 0xF000) return b; for (i = 0; i < (MAXTURNS + 1) / 2; i++) if (had[i] != 0xFFFF) had[i] = 0; } }
/* once more as long for every turn */
static void sims_more(void) { u8 i; if (!passed) return; if (simrounds < 200) simrounds++; for (i = 0; i < (MAXTURNS + 1) / 2; i++) if (had[i] != 0xFFFF) had[i] = 0; passed = 0; }
static u16 quiet; static u8 judge_piece(void) { u8 i; if ((u16)(v_ticks() - quiet) < 60) return 0; if (passed && hadplies == plies) { if (!msg || !msg[0]) return 0; say("", 3); return 1; } i = least_had(); if (i == 255) { passed = 1; sims_keep(); say("", 3); return 1; } s_start(); s_str("SIMMING. TURN "); s_num(i + 1, 0); say(line, 3); goal = SIMMAX; simticks = 300; if (simeach[opt.simtime]) { goal = simwant(i); simticks = 0; }
#ifdef ROBOT                    /* tests: shorter goes, the same rules */
  if (simticks) simticks = simticks > 30 ? 30 : simticks; else if (goal > G.j[i].n + 10) goal = G.j[i].n + 10;
#endif
  simfrom = v_ticks(); summing = i; simat = 0; show(); simfrom = v_ticks(); judge_run(i); hasgot(i, simgone()); summing = 255; simnew = 1; tally(); KEEP_SIMS return 1; }
/* MAGPIE against itself: the other side's summary. The 5150 has room for one side's plays, so there it is analyzed first */
static void go_over(void);
static void other_side(void) { sumside = you ^= 1; sim.arms = 0; msel = 0; memset(had, 0, sizeof had); passed = 0; simrounds = 1;
#ifdef FEWBEST
  judge_clear(); { u8 i; for (i = 0; i < G.n; i++) G.t[i].rank = 0; } tally(); go_over();
#else
  rack_show(G.rack[you]);
#endif
  tally(); }
/* the turns of the side looked at are analyzed, or all of them if there is room for their plays */
static void go_over(void) { u8 i; Event e; idle = 0; done = todo = 0; sumside = you; if (watching) rack_show(G.rack[you]); for (i = 0; i < G.n; i++) if (ALLSIDES || whose(i) == you) todo++;
  phase = 1; say("ANALYZING", 3); for (i = 0; i < G.n; i++) if (ALLSIDES || whose(i) == you) { show(); if (in_get(&e) && e.type == IN_KEY && e.key == KEY_ESC) break; if (!analyze(i, ENDREVIEW)) { while (in_get(&e)) ; break; } done++; tally(); } game_goto(G.n); see(); phase = 2; passed = 0; simrounds = 1; msel = 0; say("", 3); hl = 0; quiet = v_ticks(); idle = judge_piece; }
/* a game ended before its end: both still have tiles */
static u8 early(void) { u8 i, a = 0, b = 0; for (i = 0; i < 27; i++) { a |= G.rack[0][i]; b |= G.rack[1][i]; } return a && b && G.zeros < 6 && G.n < MAXTURNS; }
static void after(void) { u8 i; Event e; if (watching) you = 0; hl = G.n ? &last : 0; tarrow = 0; msel = 0; side = P_SUM; phase = 0; tally();
  if (!early()) { i = G.score[1] > G.score[0]; if (G.score[0] == G.score[1]) say("A TIE", 1); else if (!watching && i == you) say("YOU WIN!", 1); else says(who_is(i), " WINS", watching);
  for (;;) { wait_event(&e); if (leave) return; if ((e.type == IN_KEY && (e.key == KEY_ENTER || e.key == ' ')) || e.type == IN_DOWN || e.type == IN_ITEM) break; } }
#ifdef LAZY
  if (!slow_disk) save_now();
#endif
  go_over();
  for (;;) { u8 go = 0; wait_event(&e); quiet = v_ticks(); if (leave) break; if (e.type == IN_ITEM) { msel = e.key; go = 1; } else if (e.type == IN_KEY) { if (e.key == KEY_UP && msel) msel--; else if (e.key == KEY_DOWN && msel < sum.nworst) msel++; else if (e.key == KEY_ENTER) go = 1; else if (e.key == KEY_TAB && watching) other_side(); else if (e.key == 'm' && (e.mods & MOD_CTRL)) { sims_more(); quiet = v_ticks() - 61; } else if (e.key == KEY_F10) { idle = 0; { u8 s = msel; for (i = 0; i < NENDS; i++) mitem[i] = ends[i]; i = menu("MENU", NENDS, 0); msel = s; ending(i); msel = s; } idle = judge_piece; quiet = v_ticks(); } else if (e.key == ',' && (e.mods & MOD_CTRL)) options(); }
    if (go) { u8 s = msel; review(s ? sum.worst[s - 1] : 0); passed = 0; tally(); msel = s > sum.nworst ? 0 : s; idle = judge_piece; quiet = v_ticks(); } }
  idle = 0; if (simnew) { sims_save(); simnew = 0; } }

/* ---- */
#ifndef ONELEVEL
static const char *const levels[NLEVEL] = {"FULL POWER", "SIMULATION", "STATIC PLAYS", "RATED 2200", "RATED 1800", "RATED 1400", "RATED 1000"};
static const char *level_of(u8 p, u8 l) { static char b[2][24]; const char *a = p ? "MAGPIE 2: " : "MAGPIE 1: "; u8 n = 0; while (*a) b[p][n++] = *a++; a = levels[l]; while ((b[p][n++] = *a++) != 0) ; return b[p]; }
#endif
static const char *const firsts[3] = {"DRAW FOR FIRST", "YOU START", "MAGPIE STARTS"}, *const cnames[4] = {"UNTIMED", "5 MINUTES EACH", "10 MINUTES EACH", "25 MINUTES EACH"};
static u8 saved, needwords = 1, again;     /* again: from a game to the title, so NEW GAME is what is wanted */
/* 1 to go on with the saved game, 0 for a new one; leave is set to end the program */
static u8 words(void) { if (!needwords) return 1; say("READING THE WORDS", 3); show(); { u8 ok = load_words(opt.lex); read_of = 0; if (!ok) { say("THE WORDS ARE NOT THERE", 2); return 0; } } needwords = 0; say("", 3); return 1; }
static u8 title(void) { static const u8 name[6] = {13, 1, 7, 16, 9, 5}; u8 i, k, o, n, id[12]; static Play p; board_clear(); np = 0; myturn = 0; viewn = 255; for (i = 0; i < 16; i++) p.t[i] = 0; p.dir = ACROSS; p.sq = 0x73; p.len = p.n = 6; for (i = 0; i < 6; i++) p.t[i] = name[i]; see(); hl = &p; for (i = 0; i < 7; i++) { slot[i] = 255; used[i] = 0; } rmark = 0; held = 255; side = P_TITLE; say("", 3); o = saved; msel = o && again;
  for (;;) { n = 0;
#define ITEM(i, s) { id[n] = i; mitem[n++] = s; }
    if (o) ITEM(8, "GO ON WITH THE LAST GAME") ITEM(0, "NEW GAME") ITEM(9, opt.watch & 1 ? "MAGPIE VS MAGPIE" : "YOU VS MAGPIE")
#ifndef ONELEVEL
    if (opt.watch & 1) { ITEM(1, level_of(0, opt.level)) ITEM(10, level_of(1, opt.level2)) } else ITEM(1, levels[opt.level])
#endif
    if (opt.watch & 1) ITEM(11, pnames[PACE]) else ITEM(2, firsts[opt.first]) ITEM(3, cnames[opt.clk]) ITEM(4, lexlist[opt.lex]) ITEM(5, "OPTIONS") ITEM(6, "KEYS")
#ifndef N64UI
    ITEM(7, "LEAVE")
#endif
    mtitle = "MAGPIE"; mn = n; if (needwords) words(); k = menu("MAGPIE", n, msel); if (leave) return 0; if (k >= 254) continue; n = k; k = id[k]; if (k == 8) { hl = 0; return 1; }
    if (k == 0) break; if (k == 1) opt.level = opt.level == NLEVEL - 1 ? 0 : opt.level + 1; if (k == 2) opt.first = opt.first == 2 ? 0 : opt.first + 1; if (k == 3) opt.clk = (opt.clk + 1) & 3; if (k == 4) { i = opt.lex; do i = (u8)((i + 1) % nlex); while (i != opt.lex && !lex_there(i)); if (i != opt.lex) { opt.lex = i; needwords = 1; say("", 3); } } if (k == 5) options(); if (k == 6) keylist(); if (k == 9) opt.watch ^= 1; if (k == 10) opt.level2 = opt.level2 == NLEVEL - 1 ? 0 : opt.level2 + 1; if (k == 11) next_pace(); msel = n; if (k == 7) { leave = 2; return 0; } opt_save(); } hl = 0; return 0; }
/* the program is to be left: is the game on the disk, or does the person know that it is not? 0: back to the title */
static u8 kept(void) { u8 k;
#ifdef ROBOT
  { extern u8 robot_stays(void); if (robot_stays()) return 0; }
#endif
  for (;;) { side = P_TITLE; if (tosave) { say("SAVING", 3); show(); } if (save_now()) return 1; leave = 0; mitem[0] = "TRY AGAIN"; mitem[1] = "LEAVE ANYWAY"; say("CANNOT WRITE THE FILE", 2); k = menu("GAME NOT SAVED", 2, 0); say("", 3); if (leave || k == 1) return 1; if (k) return 0; } }
void app(void) { u8 r, i; extern u16 newseed(void); show_all(); plies = opt.plies; i = opt.lex; saved = game_load(); opt.lex = i;        /* only looking: the words stay those that were asked for */
  while (leave != 2 || !kept()) { again = leave == 1; leave = 0; if (title()) { if (!words()) continue; i = opt.lex;
      if (inmem) { if (glex != i) { opt.lex = glex; needwords = 1; } } else
      if (game_load() && opt.lex != i) needwords = 1; if (!words()) { opt.lex = i; continue; } game_goto(G.n); } else { if (leave) continue; if (!words()) continue; watching = opt.watch & 1; hold = 0; i = watching ? 0 : opt.first; you = 0; game_new(newseed(), i == 0 ? (u8)(v_ticks() & 1) : i - 1); G.timed = minutes[opt.clk]; G.left[0] = G.left[1] = (s16)G.timed * 60; G.frac[0] = G.frac[1] = 0; for (i = 0; i < MAXTURNS; i++) G.t[i].rank = 0; }
    if (watching) { you = 1; judge_clear(); you = 0; } judge_clear(); if (watching) you = G.turn; lit = v_ticks(); memset(had, 0, sizeof had); passed = 0; if (G.n) sims_load(); for (i = 0; i < G.n; i++) G.t[i].rank = 0; phase = 0; sim.arms = 0; sim.n = 0; before = v_ticks(); cur = 0x77; side = P_HIST; see(); rack_show(G.rack[you]); if (G.n) { last = G.t[G.n - 1].p; hl = &last; }
    while (!G.over && !leave) { KEEP_GAME saved = 1; game_ready(); running = G.timed != 0; before = v_ticks(); if (!watching && G.turn == you) { r = person(); clock_run(); running = 0; if (!r) break; { Play p; p = pv; np = 0; game_commit(&p); } } else { magpie(); if (leave) break; } last = G.t[G.n - 1].p; if (G.over && G.timed) overtime(); hl = &last; see(); if (watching) rack_show(G.rack[you = G.turn]); else rack_refill(G.rack[you]); lit = v_ticks(); say("", 3);
#ifdef ROBOT
      { extern void robot_turn(void); robot_turn(); }
#endif
      }
    if (leave == 3) { leave = 0; G.over = 1; }
    running = 0; if (leave && !G.over && G.timed) KEEP_GAME        /* with what the clock says now */ if (G.over) { KEEP_GAME saved = 1; after(); } hl = 0; idle = 0; simming = 0; limit = 0;
#ifdef LAZY
    if (!slow_disk) save_now();
#endif
  }
  slow_disk = 0; opt_save(); }
