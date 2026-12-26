/* The test build's player (tools/buildgame.sh with ROBOT=1), as ../pentium/robot.c, which it follows: instead of a person at the keys it makes keys and clicks by looking at the program's
   state, and writes down what came of them for host/check86.c on the Mac. It also takes the times: from a key to the screen it leads to. Set by lines NAME=VALUE in ROBOT.CFG beside the program:
   GAMES, SEED, STYLE 0 typing arrow, 1 move box, 2 mouse alone, 3 a mixture, 4 random events, 5 the rules of move entry, 6 the longest texts, 7 the plays of a simulation on the board, 8 what they cost
   (7 and 8 go on with a saved game that is over: TURN, SAMPLES; SHOTAT the sample to take pictures of); WCLOCK; WLEFT seconds MAGPIE begins with; SAMPLES of a
   simulation; JUDGE samples a turn; SHOTS 1: the card's memory at every screen, for tools/ram2png.py; PLAYS 1: without brackets (a build with WEIGHTS=1); HOP 1: other screen modes as the game goes; REDRAW n: at one event in n, is the picture what a full
   drawing gives; NOREVIEW 1; GSEED the game's own seed */
#include <dos.h>
#include <conio.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "sim.h"
#include "input.h"
#include "../../screen/vid.h"
#include "../../screen/vmem.h"
#include "main86.h"
#include "snap86.h"
extern u8 watching; static int item(const char *s); static void press(int i);
#define TITLE0 item("NEW GAME")
#define modal_() (side == P_MENU || side == P_KEYS || side == P_UNSEEN || side == P_PAUSE || side == P_LETTERS || choosing || (!watching && !myturn))
#define HOPPED redraw = 1;
#define QN 80
extern volatile u8 blanktry, endtry_play; extern volatile COUNT endlim; extern u8 myturn, choosing; extern u8 in_real(Event *e); u8 robot_junk = 0x6E; u16 robot_seed, robot_room = 65520U, robot_guard;
static Event q[QN]; static int qh, qt, style, games = 1, played, samples = 20, more_, judgeto = 25, hop, wclock, wleft, began, bad, shots_on, redraw_n, noreview, nshot, trace; static int lf = -1, tf = -1; static u32 rx = 1; static u32 rn(u32 n) { rx ^= rx << 13; rx ^= rx >> 17; rx ^= rx << 5; return rx % n; }
/* ---- text to OUT.TXT: %d %u %s %c %lu %02x are all there is ---- */
static char ob[200]; static u8 on_; static void oc(char c) { if (on_ < 199) ob[on_++] = c; } static void onum(u32 v, u8 w, u8 b) { char t[12]; u8 n = 0; do { t[n++] = "0123456789abcdef"[(u8)(v % b)]; v /= b; } while (v); while (n < w) t[n++] = '0'; while (n) oc(t[--n]); }
static void put_(int h, const void __far *p, u16 n) { unsigned k; if (h >= 0) _dos_write(h, p, n, &k); }
static void flush_(int h) { int k; union REGS r; r.h.ah = 0x45; r.x.bx = h; intdos(&r, &r); if (!r.x.cflag) { k = r.x.ax; _dos_close(k); } }
static void SAY_(const char *f, ...) { va_list a; on_ = 0; va_start(a, f); for (; *f; f++) if (*f != '%') oc(*f); else { u8 l = 0, w = 0; f++; if (*f == '0') { w = f[1] - '0'; f += 2; } if (*f == 'l') { l = 1; f++; } if (*f == 's') { const char *s = va_arg(a, const char *); while (s && *s) oc(*s++); } else if (*f == 'c') oc((char)va_arg(a, int)); else if (*f == '%') oc('%'); else if (l) onum(va_arg(a, u32), w, 10); else { int v = va_arg(a, int); if (*f == 'd' && v < 0) { oc('-'); v = -v; } onum((unsigned)v, w, *f == 'x' ? 16 : 10); } } va_end(a); put_(tf, ob, on_); }
#define SAY(...) { SAY_(__VA_ARGS__); flush_(tf); }
#define BAD(...) { bad++; SAY("WRONG: ") SAY(__VA_ARGS__) SAY("\n") }
static const char *swaps = "-"; static char cfg[260]; static int env(const char *n, int d) { char *p = cfg; int k = strlen(n), v, neg; while (*p) { if (!memcmp(p, n, k) && p[k] == '=') { p += k + 1; neg = *p == '-'; if (neg) p++; for (v = 0; *p >= '0' && *p <= '9'; p++) v = v * 10 + *p - '0'; return neg ? -v : v; } while (*p && *p != '\n') p++; if (*p) p++; } return d; }
static void ev(u8 type, u8 key, u8 mods, int x, int y) { Event *e = &q[qt]; if ((qt + 1) % QN == qh) return; e->type = type; e->key = key; e->mods = mods; e->x = x; e->y = y; qt = (qt + 1) % QN; }
/* ---- the time, to a millionth of a second: the timer's channel 2, and the BIOS's count for what is longer than its 55 ms ---- */
static u32 fine(void) { static u32 acc, lt; static u16 lc; static u8 first = 1; u16 c, d; u32 t, k; s32 e; _disable(); outp(0x43, 0x80); c = inp(0x42); c |= inp(0x42) << 8; t = *(volatile u32 __far *)MK_FP(0x40, 0x6C); _enable(); c = -c; if (first) { first = 0; lc = c; lt = t; } d = c - lc; k = t - lt; lc = c; lt = t; e = (s32)(k << 16) + d; if (d > 32768U && k) e -= 65536L; acc += e; return acc; }
typedef struct { const char *name; u16 n, most; u32 sum; } Span; static Span spans[9] = {{"arrow moved"}, {"tile laid"}, {"tile taken back"}, {"move box, no tile"}, {"another panel"}, {"list line"}, {"other"}, {"pointer"}, {"MAGPIE's answer"}}; static u32 t0; static u8 timing; static Event te; static struct { u8 n, np, side, cur, arrow, bn, msel, at, best, phase; } was;
static void remember(void) { was.n = G.n; was.np = np; was.side = side; was.cur = cur; was.arrow = tarrow; was.bn = bn; was.msel = msel; was.at = at; was.best = best; was.phase = phase; }
static void span(u8 i, u32 t) { u16 ms = (u16)(t / 1193); spans[i].n++; spans[i].sum += ms; if (ms > spans[i].most) spans[i].most = ms; }
#ifdef ROBOT_SMALL
#define fullredraw()
#else
static u8 fulldone; static void fullredraw(void) { u32 t; if (!env("FULL", 0) || fulldone || G.n < 3 || side == P_TITLE) return; fulldone = 1; t = fine(); show_all(); show(); t = fine() - t; SAY("full redraw, turn %d, %d tiles, mode %d: %d ms\n", G.n, 100 - G.nbag - 14, vid.mode, (int)(t / 1193UL)) }
#endif
static void timed(void) { u32 t; u8 i; fullredraw(); if (!timing) return; timing = 0; t = fine() - t0; if (side == P_TITLE) return; if (was.n != G.n) { if (G.n > was.n && !G.over && whose(G.n - 1) != you) { span(8, t); SAY("turn %d: %d tenths of a second%s, %d s left\n", G.n - 1, (int)(t / 119318UL), cutplay ? ", cut" : "", G.left[1 - you]) } return; }
  if (phase == 1 || simming) return; i = te.type == IN_MOVE ? 7 : was.side != side || was.phase != phase ? 4 : np > was.np ? 1 : np < was.np ? 2 : was.bn != bn ? 3 : was.cur != cur || was.arrow != tarrow ? 0 : was.msel != msel || was.at != at || was.best != best ? 5 : 6; span(i, t); }
/* the BIOS's own buffer is filled, with the shift keys' state set as they would be held */
static u8 bioskeys;
static int stuff(u8 k, u8 m) { static const u8 scan[26] = {0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32, 0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C}; static const u8 up[10][3] = {{0x48, 0}, {0x50, 0}, {0x4B, 0x73}, {0x4D, 0x74}, {0x47, 0x77}, {0x4F, 0x75}, {0x49, 0x84}, {0x51, 0x76}, {0x3B, 0x5E}, {0x44, 0x67}}; u16 c, tail, next; u8 ct = m & MOD_CTRL; volatile u16 __far *b = (volatile u16 __far *)MK_FP(0x40, 0); volatile u8 __far *sh = (volatile u8 __far *)MK_FP(0x40, 0x17);
  if (k >= 'a' && k <= 'z') c = scan[k - 'a'] << 8 | (ct ? k - 96 : m & MOD_SHIFT ? k - 32 : k); else if (k >= 128) { if (ct && !up[k - 128][1]) return 0; c = (ct ? up[k - 128][1] : up[k - 128][0]) << 8; } else if (k == 13) c = ct ? 0x1C0A : 0x1C0D; else if (k == 27) c = 0x011B; else if (k == 8) c = 0x0E08; else if (k == 9) c = 0x0F09; else if (k == ' ') c = 0x3920; else if (k >= '0' && k <= '9') c = (k == '0' ? 11 : k - '0' + 1) << 8 | k; else c = 0x3500 | k;
  { Event t; if (!in_decode(c, (ct ? 4 : 0) | (m & MOD_SHIFT ? 1 : 0), &t)) return 0; }      /* Ctrl+F1 and the like: the game does not know them, and the wait for them would be in vain */
  *sh = (*sh & 0xF0) | (ct ? 4 : 0) | (m & MOD_SHIFT ? 1 : 0); _disable(); tail = b[0x1C / 2]; next = tail + 2; if (next >= 0x3E) next = 0x1E; if (next == b[0x1A / 2]) { _enable(); return 0; } b[tail / 2] = c; b[0x1C / 2] = next; _enable(); return 1; }
static void key(u8 k, u8 m) { ev(IN_KEY, k, m, 0, 0); }
static void click(int x, int y) { ev(IN_MOVE, 0, 0, x, y); ev(IN_DOWN, 0, 0, x, y); ev(IN_UP, 0, 0, x, y); }
static void pull(int x, int y, int u, int v) { int i; ev(IN_MOVE, 0, 0, x, y); ev(IN_DOWN, 0, 0, x, y); for (i = 1; i <= 4; i++) ev(IN_MOVE, 0, 0, x + (u - x) * i / 4, y + (v - y) * i / 4); ev(IN_UP, 0, 0, u, v); }
static int sqx(u8 s) { return vid.l->bx + (s & 15) * vid.l->sw + vid.l->tw / 2; } static int sqy(u8 s) { return vid.l->by + (s >> 4) * vid.l->sh + vid.l->th / 2; } static int slx(u8 s) { return vid.l->rx + s * vid.l->rp + vid.l->rw / 2; } static int sly(void) { return vid.l->ry + vid.l->rh / 2; }
/* a click on what the panel offers: 0 if it is not there */
static int hit(u8 kind, u8 val, u8 mods) { int i; for (i = 0; i < nregs; i++) if (regs[i].kind == kind && regs[i].val == val && (kind == REG_ITEM || regs[i].mods == mods)) { click(regs[i].x + regs[i].w / 2, regs[i].y + regs[i].h / 2); return 1; } return 0; }
/* a key, or in the mouse's style a click on the hint that stands for it */
static void does(u8 k, u8 m) { if (style == 2) { if (!hit(REG_KEY, k, m)) BAD("no place to click for key %d %d (panel %d, phase %d)", k, m, side, phase) } else key(k, m); }
static u32 boardsum(void) { u32 s = 1; int d, i; for (d = 0; d < 2; d++) for (i = 0; i < 240; i++) { if ((i & 15) == 15) continue; s = s * 33 + let[d][i]; if (!let[d][i]) { s = s * 33 + csc[d][i]; s = s * 33 + (crs[d][i] ^ crs[d][i] >> 13); } } return s; }
static Play want; static int haswant; static u16 cuts; void s_line_(void);
static int lastonly; static void snap(u8 kind) { if (lastonly && kind != 'E') return; { static Snaphead h; static const u8 zero[4]; u8 k[4]; memset(&h, 0, sizeof h); h.magic = SNAP; h.kind = kind; h.you = watching && kind == 'T' ? 2 : you; h.plies = plies; h.blanktry = blanktry; h.endtry = endtry_play; h.lex = opt.lex; h.style = (u8)style; h.mode = vid.mode; h.endlim = endlim; h.endrev = endrev; h.cut = cutplay; h.board = kind == 'T' ? boardsum() : 0; h.size = sizeof h + sizeof(Game) + sizeof(Play) + 4 + sizeof(Sim) + 2 + 6 * sizeof(Play); k[0] = (u8)haswant; k[1] = k[2] = k[3] = 0;
  put_(lf, &h, sizeof h); put_(lf, &G, sizeof(Game)); put_(lf, &want, sizeof want); put_(lf, k, 4); put_(lf, &sim, sizeof sim); put_(lf, zero, 2); put_(lf, arm, 6 * sizeof(Play)); flush_(lf); if (kind == 'T' && cutplay) cuts++; } }
/* the card's memory in a file, as it is */
#ifdef ROBOT_SMALL
#define shot(x)
#else
static void shot(const char *what) { char n[90]; int h, i, pl; static const char hx[] = "0123456789ABCDEF"; if (!shots_on) return; strcpy(n, dir); strcat(n, "SHOTxx.RAM"); i = strlen(n) - 6; n[i] = hx[nshot >> 4 & 15]; n[i + 1] = hx[nshot & 15]; if (_dos_creat(n, 0, &h)) return; if (vid.mode < M_EGA) put_(h, MK_FP(vid.mode == M_HERC ? 0xB000 : 0xB800, 0), vid.mode == M_HERC ? 32768U : 16384U); else for (pl = 0; pl < 4; pl++) { outpw(0x3CE, pl << 8 | 4); outpw(0x3CE, 5); put_(h, MK_FP(0xA000, 0), vid.l->h * 80U); } _dos_close(h); SAY("SHOT %02x %d %s %s\n", nshot, vid.mode, vid.light ? "light" : "dark", what) if (vid.mode >= M_EGA) { u8 c[3]; SAY_("PAL %d %s", vid.mode, vid.light ? "light" : "dark"); for (i = 0; i < 16; i++) { vid_rgb((u8)i, c); SAY_(" %d %d %d", c[0], c[1], c[2]); } SAY("\n") } nshot++; }
#endif
static void invariants(void) { int n = G.nbag, i, k; if (side == P_TITLE || !G.n) return; for (k = 0; k < 2; k++) for (i = 0; i < 27; i++) n += G.rack[k][i]; for (i = 0; i < G.n; i++) if (G.t[i].p.dir <= DOWN) n += G.t[i].p.n; if (n != 100 && style != 5) BAD("%d tiles in all", n) if (cut) { BAD("a text was cut: panel %d mode %d", side, vid.mode) cut = 0; } for (k = 0; k < np; k++) if (!used[pslot[k]] || slot[pslot[k]] != (ptile[k] & BLANK ? 0 : ptile[k])) BAD("tile %d of the draft is not the rack's", k) for (i = 0, k = 0; i < 7; i++) k += used[i] != 0; if (myturn && !choosing && k != np) BAD("%d places used, %d tiles laid", k, np) }
static int tabbed, seen, wantn = -1, tries, rstage, didmenu, didhop; static u8 wsq[7], wt[7]; static int wn;
static void choose(void) { int i; if (wantn == G.n) return; wantn = G.n; tries = 0; wanted = 10; blanks = rk[0] > 1 ? 12 : 0; generate(); blanks = 0; want = top[rn(3) ? 0 : (u8)rn(ntop)]; if (!rn(30)) { memset(&want, 0, sizeof want); want.dir = PASS; } haswant = 1; wn = 0; if (want.dir <= DOWN) for (i = 0; i < want.len; i++) if (want.t[i]) { wsq[wn] = want.sq + (want.dir ? i * 16 : i); wt[wn++] = want.t[i]; } wanted = 1; }
static int slotof(u8 t) { int i; for (i = 0; i < 7; i++) if (slot[i] == t && !used[i]) return i; return -1; }
static void typed(const Play *p) { char b[40]; int i; s_start(); if (p->dir == PASS) s_str("pass"); else { s_play(p); for (i = 0; line[i]; i++) if (line[i] == '\t') line[i] = ' '; if (p->dir <= DOWN && rn(2)) { char *o = b; for (i = 0; line[i]; i++) if (line[i] != '(' && line[i] != ')') *o++ = line[i]; *o = 0; strcpy(line, b); } } for (i = 0; line[i]; i++) { char ch = line[i]; int in = p->dir <= DOWN && i > 2; if (ch >= '[' && ch <= '`') { key('1', 0); key('0' + ch - '[', 0); } else if (ch >= 'A' && ch <= 'Z') key(ch + 32, 0); else if (ch >= 'a' && ch <= 'z') key(ch, in ? MOD_SHIFT : 0); else key(ch, 0); } }
static void enter_play(void) { int st = style == 3 ? (int)(G.n / 2 % 3) : style, i, s; if (++tries > 400) { BAD("cannot enter turn %d: %d of %d laid, arrow %d at %02x, box '%s'", G.n, np, wn, tarrow, cur, box) tries = 0; wantn = -1; key(KEY_ESC, 0); return; }
  if (want.dir > DOWN && st != 1) { if (side == P_HIST && !choosing) { if (st == 2) { if (!hit(REG_KEY, KEY_F10, 0)) BAD("no menu to click") } else key(KEY_F10, 0); } else if (side == P_MENU) { int w = mn == 2 ? 1 : want.dir == EXCHANGE ? 1 : 2; if (st == 2) hit(REG_ITEM, w, 0); else key(msel == w ? KEY_ENTER : msel < w ? KEY_DOWN : KEY_UP, 0); } else if (choosing) { int c[27] = {0}, need = 0; for (i = 0; i < want.n; i++) c[want.t[i]]++; for (i = 0; i < 7; i++) if (rmark >> i & 1) c[slot[i]]--; for (i = 0; i < 27; i++) need += c[i]; if (!need) { if (st == 2) hit(REG_KEY, KEY_ENTER, 0); else key(KEY_ENTER, 0); return; } for (i = 0; i < 7; i++) if (slot[i] != 255 && !(rmark >> i & 1) && c[slot[i]] > 0) { if (st == 2) click(slx(i), sly()); else key(slot[i] ? 'a' + slot[i] - 1 : '?', slot[i] ? 0 : MOD_SHIFT); return; } } return; }
  if (st == 1) { if (np || bn || tarrow) { key(KEY_ESC, 0); if (tries > 1) return; } typed(&want); ev(IN_NONE, 1, 0, 0, 0); key(KEY_ENTER, 0); return; }
  if (side == P_LETTERS) { u8 k = 'a' + (wt[np] & 31) - 1; if (st == 2) hit(REG_KEY, k, 0); else key(k, 0); return; }
  if (np == wn) { if (pvr != OK || pv.score != want.score || pv.sq != want.sq) BAD("turn %d: laid %d points, wanted %d", G.n, pv.score, want.score) if (st == 2) hit(REG_KEY, KEY_ENTER, 0); else key(KEY_ENTER, rn(4) ? 0 : MOD_CTRL); return; }
  if (st == 2) { s = slotof(wt[np] & BLANK ? 0 : wt[np]); if (s < 0) { BAD("no tile for turn %d", G.n) return; } if (rn(2)) { click(slx(s), sly()); click(sqx(wsq[np]), sqy(wsq[np])); } else pull(slx(s), sly(), sqx(wsq[np]), sqy(wsq[np])); return; }
  if (!tarrow) { key(rn(2) ? KEY_TAB : KEY_UP, 0); return; } if (tarrow - 1 != want.dir) { key(KEY_TAB, 0); return; }
  if (cur != wsq[np]) { int r = cur >> 4, c = cur & 15, R = wsq[np] >> 4, C = wsq[np] & 15; if (np) { BAD("the arrow is at %02x, not at %02x", cur, wsq[np]) key(KEY_ESC, 0); return; } if (!rn(6)) key(KEY_UP + rn(4), 0); else if (r != R && (c == C || rn(2))) key(r < R ? KEY_DOWN : KEY_UP, 0); else key(c < C ? KEY_RIGHT : c > C ? KEY_LEFT : r < R ? KEY_DOWN : KEY_UP, 0); return; }
  { u8 l = wt[np] & 31; if (!(wt[np] & BLANK)) key('a' + l - 1, 0); else if (rn(2)) key('?', MOD_SHIFT); else key('a' + l - 1, MOD_SHIFT); } }
static void new_turns(void) { if (seen < G.n) { snap('T'); seen = G.n; haswant = 0; } }
#include "../../pentium/rwatch.h"
#ifdef ROBOT_SMALL
u8 robot_stays(void) { return 0; }       /* rules.h has it otherwise */
#endif
#ifndef ROBOT_SMALL             /* CSW24 leaves no room for these */
#include "../../pentium/rules.h"
/* the longest texts there can be, in every list: a picture of each, and cut must stay 0 */
static void longest(void) { extern s16 shown[2]; static const char *const w[6] = {"OXYPHENBUTAZONE", "DERMATOGLYPHICS", "HYPERMODERNISMS", "UNCOMFORTABLY", "MICROMINIATURES", "SWEETHEARTINGLY"}; static const char *const name[7] = {"LONGHIST", "LONGSUM", "LONGSIM", "LONGREV", "LONGHIS2", "LONGSUM2", "LONGSIM2"}; Best *b; int i, k, v;
  if (played) { side = P_TITLE; G.n = 0; key('q', MOD_CTRL); return; } played = games; memset(&G.t, 0, sizeof G.t); you = 0; watching = watch; G.turn = 0; G.n = 14; G.nbag = 7; G.timed = 1; G.score[0] = 1021; G.score[1] = 1108; G.left[0] = 1500; G.left[1] = -754; shown[0] = 1021; shown[1] = 1108; b = best_of(12);        /* only now: turn 12 is you's, so there is room for its plays, whoever began the game */
  for (v = 0; v < 2; v++) {      /* once with real words, once with the widest letter fifteen times */
    for (i = 0; i < 6; i++) for (k = 0; w[i][k]; k++) { u8 s = (9 + i) << 4 | k; view[s] = whole[s] = v ? 'W' - 64 : w[i][k] - 64; }
    for (i = 0; i < 14; i++) { Play *p = &G.t[i].p; int r = i % 6; memset(p, 0, sizeof *p); G.t[i].rank = 1; p->score = i & 1 ? 999 : 104; p->eq = i & 1 ? -8 * 123 - 3 : 8 * 999 + 7; if (i == 12) p->dir = PASS; else if (i == 13) { p->dir = EXCHANGE; p->n = 7; for (k = 0; k < 7; k++) p->t[k] = k ? 23 : 0; } else if (i == 5 || i == 11) { p->dir = DOWN; p->sq = 0x9E; p->len = 6; p->n = 3; for (k = 0; k < 6; k += 2) p->t[k] = 23 | (k ? 0 : BLANK); } else { p->sq = (9 + r) << 4; p->len = strlen(w[r]); for (k = i > 5; k < p->len; k += 2) p->t[k] = view[p->sq + k] | (k > 11 ? BLANK : 0); }
      if (i < NBEST) b->p[i] = *p; G.j[i].w = 1000; G.j[i].how = J_DECIDED; G.j[i].p = 8 * 123 + 3; }
    b->n = NBEST; G.t[12].p = b->p[NBEST > 9 ? 9 : 0]; sim.n = 30000; sim.plies = 5; sim.arms = NBEST; sim.turn = 12; for (i = 0; i < NBEST; i++) { arm[i] = b->p[i]; sim.cnt[i] = 1000; sim.win[i] = i % 3 ? i * 21250UL : 250000UL; sim.eq[i] = (i & 1 ? -8 * 123 - 3 : i & 2 ? 8 * 65 : -8 * 999) * 1000L; }
    /* the history first, with a board that can be: the tiles still to come are counted from it */ if (!v) memset(whole, 0, sizeof whole); for (k = 0; k < 15; k++) if (!v) whole[14 << 4 | k] = w[5][k] - 64; for (i = 0; !v && i < 12; i++) { Play *p = &G.t[i].p; if (i % 6 < 5) for (k = 0; k < p->len; k++) p->t[k] = view[p->sq + k]; }
    G.over = v; side = P_HIST; show_all(); show(); if (cut) { BAD("%s, mode %d: %d texts were cut", name[v * 4], vid.mode, cut) cut = 0; } shot(name[v * 4]); G.over = 0; memcpy(whole, view, sizeof whole);
    for (i = 0; i < 12 && i < NBEST; i++) G.t[i].p = b->p[i];
    for (i = 1; i < 4; i++) { static const u8 pn[4] = {P_HIST, P_SUM, P_MOVES, P_MOVES}; side = pn[i]; phase = 2; at = 12; best = i == 3 ? 10 : 1; if (i == 3) sim.n = 0; sum.nworst = 5; for (k = 0; k < 5; k++) { sum.worst[k] = k * 3; sum.count[k] = 14; } sum.w = 9999; sum.lost = 8 * 1234; np = bn = 0; show_all(); show(); if (cut) { BAD("%s, mode %d: %d texts were cut", name[i], vid.mode, cut) cut = 0; } if (!v || i < 3) shot(name[v * 4 + i]); } }
  { static const char *const b[5] = {"9D ", "PAS", "14B OXYPHENBUTAZONE", "14B OX(YPHEN)BUTAZONE", "15O WWWWWWWWWWWWWWW"}; static const u16 pts[5] = {0, 0, 999, 104, 104}; memset(whole, 0, sizeof whole); for (k = 0; k < 15; k++) whole[14 << 4 | k] = w[5][k] - 64; for (i = 0; i < 5; i++) { char n[12]; side = P_HIST; myturn = 1; strcpy(box, b[i]); bn = strlen(box); np = pts[i] != 0; psq[0] = pv.sq = 0; ptile[0] = 1; pslot[0] = 0; pvr = OK; pv.score = pts[i]; show_all(); show(); if (cut) { BAD("move box '%s', mode %d: cut", b[i], vid.mode) cut = 0; } strcpy(n, "BOX0"); n[3] += i;         /* no sprintf: with it the test build has no room left for CSW24 */
    shot(n); } np = bn = 0; box[0] = 0; myturn = 0; }
  SAY("the longest plays looked at\n") side = P_TITLE; G.n = 0; key('q', MOD_CTRL); }
#endif
static int quitat, resume, pauses, paused = -1; static u32 ticks_(void) { return *(volatile u32 __far *)MK_FP(0x40, 0x6C); }
static u8 lastp = 99; static u32 waited; static int simturn;
/* is the picture, drawn change by change, what a complete drawing gives? Sums over the card's memory */
static void sums(u16 *a) { u16 i, k, s, n = vid.mode < M_EGA ? vid.mode == M_HERC ? 32 : 16 : (u16)((vid.l->h * 80UL + 1023) >> 10); u8 pl, np_ = vid.mode < M_EGA ? 1 : 4; u16 __far *p; for (i = 0; i < 40; i++) a[i] = 0; for (pl = 0; pl < np_; pl++) { if (np_ > 1) { outpw(0x3CE, pl << 8 | 4); outpw(0x3CE, 5); } p = (u16 __far *)MK_FP(vid.mode < M_HERC ? 0xB800 : vid.mode == M_HERC ? 0xB000 : 0xA000, 0); for (i = 0; i < n; i++) { s = a[i]; for (k = 0; k < 512; k++) s = s * 3 + *p++; a[i] = s; } } }
#ifdef ROBOT_SMALL
#define redrawn()
#else
static void redrawn(void) { static u16 a[40], b[40]; int i, n = 0; if (!redraw_n || redraw_n > 1 && rn(redraw_n) || side == P_SUM && phase == 1) return; if (shots_on == 2) { int n0 = nshot; shot("BEFORE"); nshot = n0; } sums(a); show_all(); show(); sums(b); for (i = 0; i < 40; i++) n += a[i] != b[i]; if (n) { if (shots_on == 2) { nshot++; shot("AFTER"); } BAD("panel %d, mode %d, turn %d, last key %d type %d: %d KB of the picture are not what a full drawing gives", side, vid.mode, G.n, te.key, te.type, n) } }
#endif
/* ---- the plays of a simulation on the board ---- */
/* 1193182 a second, 4 clocks each on a 5150: the BIOS's count and the counter under it, which exact_start() has made one that runs down once a tick */
static void exact_start(void) { _disable(); outp(0x43, 0x34); outp(0x40, 0); outp(0x40, 0); _enable(); }
static u32 exact(void) { u16 c; u8 irr; u32 t; _disable(); outp(0x43, 0); c = inp(0x40); c |= inp(0x40) << 8; outp(0x20, 0x0A); irr = inp(0x20) & 1; t = *(volatile u32 __far *)MK_FP(0x40, 0x6C); _enable(); c = -c; if (irr && c < 32768U) t++; return (t << 16) + c; }
#define BENCHN 40
static u32 took[2][BENCHN], drew[3][BENCHN], stay, stays, b0, b1; static u8 bpass, bstage, shown_; static int nstay;
#ifdef ROBOT_SMALL
#define simcheck(n)
#else
/* the picture left of the panel */
static u16 leftsum(void) { u16 s = 1, o, n = vid.mode == M_HERC ? 32768U : vid.mode < M_HERC ? 16384U : vid.l->h * 80U, w = vid.l->panx * vid.bpp / 8, p = vid.mode == M_HERC ? 90 : 80; u8 k, m = vid.mode < M_EGA ? 1 : 4; u8 __far *q = (u8 __far *)MK_FP(vid.mode < M_HERC ? 0xB800 : vid.mode == M_HERC ? 0xB000 : 0xA000, 0); if (m > 1) w = vid.l->panx / 8;
  for (k = 0; k < m; k++) { if (m > 1) { outpw(0x3CE, k << 8 | 4); outpw(0x3CE, 5); } for (o = 0; o < n; o++) { u16 c = vid.mode < M_EGA ? (o & 0x1FFF) : o; if (vid.mode < M_EGA && c >= (u16)(p * (vid.l->h / (vid.mode == M_HERC ? 4 : 2)))) continue; if (c % p < w) s = s * 3 + q[o]; } } return s; }
static int simseen, simdrawn, shotat;
static void simcheck(u8 n) { int i, k = 0, z = 0; static char w[8]; u16 a, b;  for (i = 0; i < 240; i++) { if ((view[i] & SIMSQ) && view[i] != SIMSQ) k++; if ((view[i] & (SIMSQ | BLANK)) == (SIMSQ | BLANK)) z = 1; } if (k) simseen++; if (shotat < 0 ? z && nshot < -shotat : sim.n == shotat - 1) { strcpy(w, "PLY0"); w[3] = '0' + n; show(); shot(w); }
  if (redraw_n) { show(); a = leftsum(); show_all(); show(); b = leftsum(); simdrawn++; if (a != b) BAD("sample %d, play %d: the board is not what a full drawing gives", sim.n, n)
    for (i = 0; n != 255 && i < 240; i++) if ((i & 15) != 15 && (view[i] == SIMSQ ? 0 : view[i] & 0x9F) != let[0][i]) { BAD("turn %d, sample %d of play %d, play %d: %02x shows %02x, the simulation has %02x", at, sim.n, sim_next(), n, i, view[i], let[0][i]) break; } } }
#endif
void robot_sim(u8 after, u8 n) { static u32 t0; u32 t = exact(); if (!after) { if (!n) { if (shown_) { stay = t - b1; stays += stay; nstay++; } shown_ = 0; b0 = t; if (bstage && sim.n < BENCHN) took[bpass][sim.n] = t; } t0 = exact(); return; }
  t -= t0; if (bstage && sim.n < BENCHN && n < 3) drew[n][sim.n] = t; if (style == 7) simcheck(n); shown_ = 1; b1 = exact(); }
/* the way from the title to turn TURN of a finished game; 1 when it is there */
static int tothere(int turn) { static u8 in; if (side == P_TITLE) { if (played) key('q', MOD_CTRL); else if (item("GO ON") < 0) { BAD("no game to go on with") exit(1); } else key(KEY_ENTER, 0); return 0; } if (side == P_MENU && mn == 2 && played) { key(msel == 1 ? KEY_ENTER : KEY_DOWN, 0); return 0; }
  if (side == P_SUM) { if (played) { key('q', MOD_CTRL); return 0; } if (phase == 1) key(KEY_ESC, 0); else key(KEY_ENTER, 0); return 0; } if (side != P_MOVES) return 1; if (at < turn) { key(KEY_RIGHT, 0); return 0; } if (at > turn) { key(KEY_LEFT, 0); return 0; } if (!G.t[at].rank) { key(KEY_ENTER, 0); return 0; } return 1; }
static void nosums(void) { memset(sim.win, 0, sizeof sim.win); memset(sim.eq, 0, sizeof sim.eq); memset(sim.util, 0, sizeof sim.util); memset(sim.cnt, 0, sizeof sim.cnt); sim.n = 0; }
/* what single squares cost: MICRO=1 */
static void micro(void) { static const char *const n_[] = {"simulated tile", "simulated blank", "tile kept", "empty kept", "premium kept", "tile not kept", "empty not kept", "premium not kept"}; static const u8 tl[] = {13, 13 | BLANK, 13, 0, 0, 13, 0, 0}, kd[] = {Q_SIM, Q_SIM, Q_TILE, Q_EMPTY, Q_EMPTY, Q_TILE, Q_EMPTY, Q_EMPTY}, bo[] = {0, 0, 0, 0, 4, 0, 0, 4}; u8 i, k; u32 t, a; for (i = 0; i < 8; i++) { a = 0; for (k = 0; k < 16; k++) { if (i > 4) vid_epoch++; else if (i > 1) d_square(k & 7, k >> 1, tl[i], kd[i], bo[i], 0); t = exact(); d_square(k & 7, k >> 1, tl[i], kd[i], bo[i], 0); a += exact() - t; } SAY("%s: %lu clocks\n", n_[i], a >> 2) } show_all(); show(); }
/* the same samples without the plays and with them */
static void bench(void) { static Sim s0; int i; u32 a, b, d; if (!tothere(env("TURN", 6)) || side != P_MOVES) return; if (!bstage) { if (!simming) { exact_start(); if (env("MICRO", 0)) micro(); opt.simtime = 4; key('m', MOD_CTRL); return; } nosums(); bstage = 1; bpass = 0; opt.sharp |= O_NOSHOW; redraw = 1; return; }
  if (sim.n < samples) return; if (!bpass) { s0 = sim; nosums(); bpass = 1; opt.sharp &= ~O_NOSHOW; redraw = 1; return; }
  if (memcmp(s0.win, sim.win, sizeof sim.win) || memcmp(s0.eq, sim.eq, sizeof sim.eq) || memcmp(s0.util, sim.util, sizeof sim.util) || memcmp(s0.cnt, sim.cnt, sizeof sim.cnt)) BAD("other results with the plays shown")
  SAY("turn %d, bag %d, mode %d, squares kept %s; in 1193182ths of a second, 4 clocks each: sample, without, with, more, drawing 0 1 2\n", at, G.t[at].bag, vid.mode, FP_SEG(kept_room) == preseg ? "among the beginnings" : "apart") for (i = 0; i + 1 < sim.n && i + 1 < BENCHN; i++) { a = took[0][i + 1] - took[0][i]; b = took[1][i + 1] - took[1][i]; d = b - a; SAY("B %d %lu %lu %s%lu %lu %lu %lu\n", i, a, b, b < a ? "-" : "", b < a ? a - b : d, drew[0][i], drew[1][i], drew[2][i]) }
  SAY("the last play stands %lu on average before the next sample\n", nstay ? stays / nstay : 0) bstage = 0; played = games; key(KEY_ESC, 0); }
#ifndef ROBOT_SMALL
/* every way in which a simulation stops: the board must be the turn's own again, to the last pixel. PLAN: the turns */
static void simboard(void) { static u8 st, way, way0; static int turn = -1, n0, last; static u16 a, asum, alook; static int seen0; static u32 look0; u16 b; static const char *const wn_[] = {"Ctrl+M", "another turn", "the menu", "the keys", "the list", "its end", "leaving", "switched off"};
  if (turn < 0) { turn = env("TURN", 2); last = env("LAST", 22); shotat = env("SHOTAT", 0); } if (st < 2 && side == P_SUM && phase == 2 && !played && way == 7) { asum = leftsum(); }
  if (st == 0) { if (!tothere(turn) || side != P_MOVES) return; if (whose(turn) != you) { turn++; return; } if (best) { key(KEY_UP, 0); return; } a = leftsum(); opt.simtime = 0; way = env("WAY", -1) >= 0 ? env("WAY", 0) : (way + (turn > env("TURN", 2))) % 8; if (way == 4) opt.simtime = 4; key('m', MOD_CTRL); st = 1; n0 = sim.turn == at ? sim.n : 0; tries = 0; return; }
  if (st == 1) { if (!simming && way != 5 && !(simdone && sim.n)) { if (++tries > 9) { SAY("turn %d: nothing to simulate\n", turn) st = 9; } return; } if (simming && way == 5) return; if (simming && sim.n < n0 + 4 + turn % 5) return; if (!simming) { way0 = way; way = 5; st = 3; return; } way0 = way;
    if (way == 0) key('m', MOD_CTRL); else if (way == 1) key(KEY_RIGHT, 0), key(KEY_LEFT, 0); else if (way == 2) key(KEY_F10, 0); else if (way == 3) key(KEY_F1, 0); else if (way == 4) key(KEY_DOWN, 0); else if (way == 6) key(KEY_ESC, 0); else if (way == 7) { opt.sharp |= O_NOSHOW; redraw = 1; } st = 3; return; }
  /* the play chosen is seen at once, for 5 seconds; then the samples again; and it stands there when they have stopped */
  if (st == 3 && way == 4) { int i; if (!best) { BAD("the list does not move") st = 9; return; } for (i = 0; i < 240; i++) if (view[i] & SIMSQ) { BAD("turn %d, the list: simulated tiles beside the play chosen", turn) break; } alook = leftsum(); show_all(); show(); if (leftsum() != alook) BAD("turn %d, the list: not what a full drawing gives", turn) if (shotat) shot("LIST"); seen0 = simseen; look0 = ticks_(); st = 10; return; }
  if (st == 10) { u32 d = ticks_() - look0; if (simming && simseen == seen0) { if (d > 18 * 40) { BAD("turn %d, the list: the samples do not come back", turn) st = 9; } return; } if (simming) { if (d < 88) BAD("turn %d, the list: the play stood for %lu ticks only", turn, d) SAY("turn %d, the list: samples back after %lu ticks\n", turn, d) key('m', MOD_CTRL); } st = 11; return; }
  if (st == 11) { if (simming) return; if (leftsum() != alook) BAD("turn %d, the list: another board after the simulation than when the play was chosen", turn) key(KEY_UP, 0); st = 12; return; }
  if (st == 12) { if (best) { key(KEY_UP, 0); return; } if (leftsum() != a) BAD("turn %d, the list: another board than before", turn) st = 9; return; }
  if (st == 3) { if (way == 6) { if (side != P_SUM) BAD("not left") st = 9; return; } if (way == 1 && at != turn) { key(KEY_LEFT, 0); return; } b = leftsum(); if (a != b) BAD("turn %d, %s: another board than before (panel %d)", turn, wn_[way], side) if (way == 2 || way == 3) { if (way == 2) { if (shotat) shot("OPTIONS"); { int i; for (i = 0; i < 6; i++) key(KEY_DOWN, 0); } key(KEY_ENTER, 0); st = 5; return; } key(KEY_ENTER, 0); st = 13; return; } if (way == 7) { st = 4; return; } st = 9; return; }
  if (st == 13) { if (side == P_KEYS) key(KEY_ESC, 0); st = 4; return; }       /* the keys' second page; redrawn() has looked at it */
  if (st == 5) { if (!(opt.sharp & O_NOSHOW) || !mitem[6] || strcmp(mitem[6], "SHOW SIM PLAYS OFF")) BAD("SHOW SIM PLAYS is not off") if (shotat) shot("OFF"); key(KEY_ENTER, 0); st = 6; return; }
  if (st == 6) { if (opt.sharp & O_NOSHOW) BAD("SHOW SIM PLAYS is not on again") key(KEY_ESC, 0); st = 4; return; }
  if (st == 4) { opt.sharp &= ~O_NOSHOW; if (simming) { key('m', MOD_CTRL); return; } b = leftsum(); if (a != b) BAD("turn %d, %s and Ctrl+M: another board than before", turn, wn_[way]) st = 9; return; }
  if (st == 9) { st = 0; way = way0; turn += 2; if (turn > last || turn >= G.n) { played = games; SAY("simulated plays: %d boards with some on them, %d compared\n", simseen, simdrawn) key(side == P_SUM ? 'q' : KEY_ESC, side == P_SUM ? MOD_CTRL : 0); } } }
#endif
static void decide(void) { if (env("OPTS", 0)) { static u8 st_; if (st_ == 1) { st_ = 2; shot("OPTIONS"); key(KEY_ESC, 0); return; } if (side == P_TITLE && !st_) { if (msel == TITLE0 + 4) { st_ = 1; key(KEY_ENTER, 0); } else key(KEY_DOWN, 0); return; } } if (quitat && myturn && G.n >= quitat && side == P_HIST && viewn == 255 && !choosing) { new_turns(); SAY("left at turn %d, %d - %d\n", G.n, G.score[you], G.score[1 - you]) quitat = 0; played = games; key('q', MOD_CTRL); return; } if (resume && side == P_TITLE) { if (item("GO ON") < 0) BAD("no game to go on with") resume = 0; key(KEY_ENTER, 0); return; } if (pauses && (myturn || G.over && (side == P_SUM && !phase && pauses < 2 || simming)) && 100 * G.n + side + 50 * phase != paused) { static u32 since; if (!since) since = ticks_(); if (ticks_() - since < 40) return; since = 0; paused = 100 * G.n + side + 50 * phase; } if (trace) SAY("n %d turn %d side %d phase %d np %d bn %d arrow %d cur %02x choosing %d tries %d want %d at %d simturn %d sim.n %u best %d rstage %d simming %d bios %d ms %lu bag %d\n", G.n, G.turn, side, phase, np, bn, tarrow, cur, choosing, tries, want.dir, at, simturn, sim.n, best, rstage, simming, *(u16 __far *)MK_FP(0x40, 0x1A) != *(u16 __far *)MK_FP(0x40, 0x1C), now_ms(), G.t[at].bag) if (side != lastp) { lastp = side; tries = 0; } invariants(); redrawn();
#ifndef ROBOT_SMALL
  if (style == 7) { simboard(); return; }
  if (style == 5) { rules(); return; } if (style == 6) { if (side == P_TITLE && !played) key(msel == TITLE0 ? KEY_ENTER : KEY_UP, 0); else longest(); return; } if (style == 4) { fuzz(); return; }
#endif
  if (style == 8) { bench(); return; }
 
  if (side == P_TITLE) { static int shots; if (!shots) { shots = 1; shot("TITLE"); } seen = 0; wantn = -1; rstage = 0; tabbed = 0; didmenu = 0; tries++; if (tries > 100) { BAD("lost in the title") exit(1); } if (played >= games) { if (style == 2) press(item("LEAVE")); else key('q', MOD_CTRL); return; } if (rwatch_title()) return; if (opt.clk != wclock) { press(TITLE0 + 3); return; } if (env("FIRST", 9) < 3) opt.first = (u8)env("FIRST", 0); press(TITLE0); return; }
  if (side == P_MENU && mn == 2 && (played >= games || rstage > 5)) { if (style == 2) hit(REG_ITEM, 1, 0); else key(msel == 1 ? KEY_ENTER : KEY_DOWN, 0); return; }
  if (side == P_KEYS || side == P_UNSEEN || side == P_PAUSE) { static u8 p; if (watching && side == P_UNSEEN && !p) { p = 1; shot("UNSEEN"); } does(side == P_PAUSE ? KEY_ENTER : KEY_ESC, 0); return; }
  if (!G.over && !watching) new_turns(); if (rwatch_new()) return; if (G.over) { new_turns(); if (side == P_SUM) { if (phase == 2 && !rstage) rstage = 1; if (phase == 0) { if (!rstage) { rstage = 1; snap('E'); shot("OVER"); if (noreview) { played++; SAY("game %d: %d turns, %d - %d\n", played, G.n, G.score[you], G.score[1 - you]) if (played >= games) { rstage = 6; key('q', MOD_CTRL); return; } rstage = 6; does('n', MOD_CTRL); return; } } does(KEY_ENTER, 0); return; } if (phase == 1) return; if (rstage == 1) { if (watching && you != tabbed) BAD("the summary is of side %d", you) snap('R'); rstage = 2; waited = now_ms(); } if (rstage == 2) { int i, k = 0; for (i = 0; i < G.n; i++) if (whose(i) == you && G.j[i].how != J_SOLVED && G.j[i].n < judgeto) k++; if (k && now_ms() - waited < 900000UL) return; if (k) BAD("%d turns still without %d samples", k, judgeto) snap('J'); shot("REVIEW"); rstage = 3; if (style == 2) hit(REG_ITEM, 0, 0); else key(KEY_ENTER, 0); return; } if (watching && rstage == 55 && !tabbed) { tabbed = 1; rstage = 1; does(KEY_TAB, 0); return; } rstage = 6; if (played < games) { played++; SAY("game %d: %d turns, %d - %d\n", played, G.n, G.score[you], G.score[1 - you]) } does('n', MOD_CTRL); return; }
    if (side == P_MOVES) { static int steps_; if (rstage == 3) { rstage = 4; steps_ = 0; simturn = G.n > 4 ? 2 + (int)rn(G.n - 4) : 0; } if (rstage == 4) { if (at != simturn && steps_++ < 100) { does(KEY_RIGHT, 0); return; } if (!G.t[at].rank) { does(KEY_ENTER, 0); return; } if (!simming) { does('m', MOD_CTRL); rstage = 5; waited = now_ms(); } return; } if (rstage == 5) { if (!simming && !simdone && sim.n && sim.n < samples && now_ms() - waited < 600000UL) { does('m', MOD_CTRL); more_++; return; } if (simming && sim.n < samples && now_ms() - waited < 600000UL) return; if (best == 0) { if (style == 2) { order(); hit(REG_ITEM, ord[0], 0); } else key(KEY_DOWN, 0); return; } shot("SIM"); { int p, last = 9999, v, m; order(); for (p = 0; p < best_of(at)->n; p++) { for (m = 0; m + 1 < sim.arms && !same_play(&best_of(at)->p[ord[p] - 1], &arm[m]); m++) ; v = sim.cnt[m] ? (int)(sim.win[m] * 4 / sim.cnt[m]) : 0; if (v > last) BAD("the list is not in order at %d: %d after %d", p, v, last) last = v; } } if (simming) { does('m', MOD_CTRL); } snap('S'); rstage = 55; return; } if (rstage == 55) { does(KEY_ESC, 0); return; } } return; }
  if (watching) { rwatch_play(); return; } new_turns(); if (!myturn) return; if (viewn != 255) { does('f', MOD_CTRL); return; }
  if (side == P_HIST && !np && !bn && !choosing && didmenu != G.n) { didmenu = G.n; if (G.n >= 10 && G.n < 12) { shot("GAME"); if (hit(REG_KEY, KEY_F10, 0)) { ev(IN_NONE, 2, 0, 0, 0); key(KEY_ESC, 0); return; } } if (style != 2 && !rn(6)) { static const u8 x[6] = {'j', 'k', KEY_LEFT, KEY_RIGHT, 'b', 'p'}; key(x[rn(6)], MOD_CTRL); return; } if (hop && G.n % 4 < 2) { u8 m; do m = (u8)rn(5); while (!(vid.modes >> m & 1)); mode_try(m); redraw = 1; return; } if (style == 2 && G.n && !rn(4)) { hit(REG_ITEM, G.n - 1, 0); return; } }
  choose(); if (np == 2 && side == P_HIST && G.n >= 8 && G.n < 10) { static int d = -1; if (d != played) { d = played; shot("LAID"); } } enter_play(); }
extern unsigned _STACKLOW; static u8 *lowsp; static u16 loadms;
void robot_start(void) { u8 *p, x; int h; unsigned k = 0; char n[90]; lowsp = (u8 *)_STACKLOW; for (p = lowsp + 4; p < &x - 64; p++) *p = 0xA5; outp(0x61, (inp(0x61) & 0xFC) | 1); outp(0x43, 0xB4); outp(0x42, 0); outp(0x42, 0); t0 = fine();
  strcpy(n, dir); strcat(n, "ROBOT.CFG"); if (!_dos_open(n, O_RDONLY, &h)) { _dos_read(h, cfg, sizeof cfg - 1, &k); _dos_close(h); } robot_seed = (u16)env("GSEED", 0); robot_junk = (u8)env("JUNK", 0x6E); if (env("ROOM", 0)) robot_room = (u16)(env("ROOM", 0) * 16); }
#ifdef ROBOT_SMALL
#define sums_()
#else
/* sums over the words and leaves as they stand in memory: the same at the end as at the start, and as on every other machine */
extern u16 LS[6], dirseg, midseg, topseg, lseg; static u16 segsum(u16 sg, u16 n) { u16 a = 1, i; u16 __far *q = (u16 __far *)MK_FP(sg, 0); for (i = 0; i < n; i++) a = a * 3 + q[i]; return a; }
static void sums_(void) { extern u16 delta; u16 i, last = LS[0]; SAY_("tables:"); for (i = 0; i < 6 && LS[i]; i++) if (i < 5 && LS[i + 1] || i && LS[i]) { SAY_(" %04x:%04x", LS[i], segsum(LS[i], delta)); last = LS[i]; } SAY_(" d %04x:%04x m %04x:%04x t %04x:%04x l %04x:%04x p %04x k %04x\n", dirseg, segsum(dirseg, 5000), midseg, segsum(midseg, 20000), topseg, segsum(topseg, 5000), lseg, segsum(lseg, 15732), preseg, FP_SEG(kept_room)); }
#endif
static void begin(void) { char n[90]; began = 1; style = env("STYLE", 0); games = env("GAMES", 1); samples = env("SAMPLES", 20); judgeto = env("JUDGE", 25); hop = env("HOP", 0); wclock = env("WCLOCK", 0); wleft = env("WLEFT", 0); shots_on = env("SHOTS", 0); redraw_n = env("REDRAW", 0); lastonly = env("LASTONLY", 0); quitat = env("QUITAT", 0); resume = env("RESUME", 0); if (style > 6) resume = 0; pauses = env("PAUSES", 0); trace = env("TRACE", 0); noreview = env("NOREVIEW", 0); rwatch_begin(); if (env("PLAYS", 2) < 2) opt.styled = (u8)env("PLAYS", 0); rx = env("SEED", 1) * 2654435761UL + style + 1; strcpy(n, dir); strcat(n, "OUT.TXT"); _dos_creat(n, 0, &tf); strcpy(n, dir); strcat(n, "ROBOT.LOG"); _dos_creat(n, 0, &lf); if (lf < 0) exit(3);
  SAY("%s, style %d, mode %d of %02x, DOS %d.%d. From the start to the title %lu ms; %u bytes for beginnings, squares kept %s; disks asked for: %s\n", lexlist[opt.lex], style, vid.mode, vid.modes, _osmajor, _osminor, (fine() - t0) / 1193, workroom, FP_SEG(kept_room) == preseg ? "among them" : "apart", swaps) { unsigned most = 0; _dos_allocmem(0xFFFF, &most); SAY("%u paragraphs of memory left, the program at %04x%s%s\n", most, _psp, notice ? ", " : "", notice ? notice : "") } sums_(); }
u8 in_ready(void) { if (!began) return 0; return qh != qt && q[qh].type != IN_NONE; }
#ifndef ROBOT_SMALL
/* the other floppy put into the only drive, played by renaming: what is on disk 2 is X*.* while disk 1 is in, and the other way round (SWAP=1) */
static void swap(u8 two) { static const char *const a[5] = {"NWL23.LV8", "NWL23.PDW", "MAGPIE.FNT", "CSW24.LV8", "CSW24.PDW"}; u8 i, on2; char x[14], y[14], *f, *t; for (i = 0; i < 5; i++) { on2 = a[i][6] == 'P'; strcpy(x, a[i]); strcpy(y, a[i]); y[0] = 'X'; if (on2 == two) { f = y; t = x; } else { f = x; t = y; } { union REGS r; struct SREGS g; segread(&g); g.es = g.ds; r.h.ah = 0x56; r.x.dx = (unsigned)f; r.x.di = (unsigned)t; intdosx(&r, &r, &g); } } }
#else
#define swap(two)
#endif
u8 in_get(Event *e) { static u32 loops; if (msg && !memcmp(msg, "DISK ", 5) && env("SWAP", 0)) { static u8 odd; static char said[40]; u8 two = msg[5] == '2'; if (odd ^= 1) return 0; swap(two); strcat(said, two ? "2" : "1"); swaps = said; e->type = IN_KEY; e->key = KEY_ENTER; e->mods = 0; return 1; } if (!began) begin(); if (wleft && G.timed && side != P_TITLE && !G.over && G.n < 2) G.left[1 - you] = wleft;
  if (bioskeys) { if (in_real(e)) { bioskeys = 0; te = *e; return 1; } if (++loops < 20000) return 0; BAD("a key was lost") bioskeys = 0; }
  timed(); if (qh == qt) { decide(); if (qh == qt) return 0; } loops = 0; remember(); *e = q[qh]; qh = (qh + 1) % QN; if (e->type == IN_NONE) { if (e->key == 2) shot("MENU"); return 0; }
  t0 = fine(); timing = 1; te = *e; if (e->type == IN_KEY && stuff(e->key, e->mods)) { bioskeys = 1; if (in_real(e)) { bioskeys = 0; te = *e; return 1; } return 0; } if (e->type != IN_KEY) { mx = e->x; my = e->y; } return 1; }
void robot_end(void) { int i, k; u8 *p; u32 t; if (tf < 0) return; rwatch_end(); sums_(); 
#ifndef ROBOT_SMALL
  if (robot_guard) { u8 __far *g = (u8 __far *)MK_FP(robot_guard - 1, 0); for (i = 1023, k = 0; i >= 0; i--) if (g[16 + i] != 0xA5) k++; SAY("behind the beginnings: %d bytes changed; the block's own head: %02x %02x %02x %02x %02x\n", k, g[0], g[1], g[2], g[3], g[4]) } 
#endif
  for (i = 0; i < 9; i++) if (spans[i].n) SAY("%s: %u times, %lu ms, at most %u\n", spans[i].name, spans[i].n, spans[i].sum / spans[i].n, spans[i].most) for (p = lowsp + 4; *p == 0xA5; p++) ; k = (int)(p - lowsp);
  SAY("stack: %d bytes never used; %d of MAGPIE's turns ended by the clock\n%d games, %d wrong\nEND\n", k, cuts, played, bad) _dos_close(tf); _dos_close(lf); }
