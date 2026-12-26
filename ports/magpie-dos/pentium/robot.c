/* The test build's player (-DROBOT): instead of a person at the keys it makes keys and clicks, by looking at the program's state, and writes down what came of them (snap.h) for
   host/check.c on the Mac. The same on the Mac and under DOS. Set by the environment: GAMES, SEED, STYLE 0 typing arrow, 1 move box, 2 mouse alone, 3 a mixture, 4 random events, 5 the
   rules of move entry one by one, 6 the panel with the longest plays, scores, clocks and figures there can be; WLEVEL, WCLOCK; SAMPLES of a simulation; JUDGE samples a turn; SHOTS a prefix for pictures; PLIES of a simulation; RESUME 1: goes on with the game that is there; HOP 1: change the screen mode as the game goes; PLAYS, SWITCH and STYLE 7: styledrobot.h */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "sim.h"
#include "heat.h"
#include "input.h"
#include "../screen/vid.h"
#include "../screen/big.h"
#include "data.h"
#include "wmp.h"
#include "snap.h"
#include "../dxtiles/dxtiles.h"
extern volatile u8 blanktry, bagtry, bagdone, endtry_play; extern volatile COUNT endlim; extern u8 myturn, choosing; extern u16 goal_;
static Event q[600]; static int qh, qt; static int style, games = 1, played, samples = 20, more_, judgeto = 25, hop, wlevel, wclock, began, bad; static FILE *lf, *tf; static u32 rx = 1; static u32 rn(u32 n) { rx ^= rx << 13; rx ^= rx >> 17; rx ^= rx << 5; return rx % n; }
static int env(const char *n, int d) { const char *e = getenv(n); return e && *e ? atoi(e) : d; }
#define SAY(...) { fprintf(tf, __VA_ARGS__); fflush(tf); }
#define BAD(...) { bad++; SAY("WRONG: ") SAY(__VA_ARGS__) SAY("\n") }
#ifdef HOST
u8 in_mouse = 1; s16 mx = 300, my = 100; static s16 sw_, sh_; void in_start(u8 m) { in_mouse = m; } void in_screen(u16 w, u16 h) { if (sw_) { mx = (long)mx * w / sw_; my = (long)my * h / sh_; } sw_ = w; sh_ = h; } void in_end(void) { } 
#else
extern u8 in_real(Event *e);
#endif
static void ev(u8 type, u8 key, u8 mods, int x, int y) { Event *e = &q[qt]; if ((qt + 1) % 600 == qh) return; e->type = type; e->key = key; e->mods = mods; e->x = x; e->y = y; qt = (qt + 1) % 600; }
#ifndef HOST            /* under DOS the keys go through the BIOS's own buffer: INT 16h, AH = 05h, with the shift keys' state set as they would be held */
#include <dpmi.h>
#include <go32.h>
#include <sys/farptr.h>
static u8 bioskeys;
static int stuff(u8 k, u8 m) { static const u8 scan[26] = {0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32, 0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C}; static const u8 up[10][3] = {{0x48, 0x8D}, {0x50, 0x91}, {0x4B, 0x73}, {0x4D, 0x74}, {0x47, 0x77}, {0x4F, 0x75}, {0x49, 0x84}, {0x51, 0x76}, {0x3B, 0x5E}, {0x44, 0x67}}; __dpmi_regs r; u16 c; u8 ct = m & MOD_CTRL;
  if (k >= 'a' && k <= 'z') c = scan[k - 'a'] << 8 | (ct ? k - 96 : m & MOD_SHIFT ? k - 32 : k); else if (k >= 128) c = (ct ? up[k - 128][1] : up[k - 128][0]) << 8 | (k < 136 && k != 0 ? 0xE0 : 0); else if (k == 13) c = ct ? 0x1C0A : 0x1C0D; else if (k == 27) c = 0x011B; else if (k == 8) c = 0x0E08; else if (k == 9) c = 0x0F09; else if (k == ' ') c = 0x3920; else if (k >= '0' && k <= '9') c = (k == '0' ? 11 : k - '0' + 1) << 8 | k; else c = 0x3500 | k;
  _farpokeb(_dos_ds, 0x417, (_farpeekb(_dos_ds, 0x417) & 0xF0) | (ct ? 4 : 0) | (m & MOD_SHIFT ? 1 : 0)); memset(&r, 0, sizeof r); r.h.ah = 5; r.x.cx = c; __dpmi_int(0x16, &r); return r.h.al == 0; }
#endif
static void key(u8 k, u8 m) { ev(IN_KEY, k, m, 0, 0); }
static void click(int x, int y) { ev(IN_MOVE, 0, 0, x, y); ev(IN_DOWN, 0, 0, x, y); ev(IN_UP, 0, 0, x, y); }
static void pull(int x, int y, int u, int v) { int i; ev(IN_MOVE, 0, 0, x, y); ev(IN_DOWN, 0, 0, x, y); for (i = 1; i <= 4; i++) ev(IN_MOVE, 0, 0, x + (u - x) * i / 4, y + (v - y) * i / 4); ev(IN_UP, 0, 0, u, v); }
static int sqx(u8 s) { return vid.l->bx + (s & 15) * vid.l->sw + vid.l->tw / 2; } static int sqy(u8 s) { return vid.l->by + (s >> 4) * vid.l->sh + vid.l->th / 2; } static int slx(u8 s) { return vid.l->rx + s * vid.l->rp + vid.l->rw / 2; } static int sly(void) { return vid.l->ry + vid.l->rh / 2; }
/* a click on what the panel offers: 0 if it is not there */
static int hit(u8 kind, u8 val, u8 mods) { int i; for (i = 0; i < nregs; i++) if (regs[i].kind == kind && regs[i].val == val && (kind == REG_ITEM || regs[i].mods == mods)) { click(regs[i].x + regs[i].w / 2, regs[i].y + regs[i].h / 2); return 1; } return 0; }
/* a key, or in the mouse's style a click on the hint that stands for it */
static void does(u8 k, u8 m) { if (style == 2) { if (!hit(REG_KEY, k, m)) BAD("no place to click for key %d %d (panel %d, phase %d)", k, m, side, phase) } else key(k, m); }
extern u8 watching; static int item(const char *s); static void press(int i);
#define TITLE0 item("NEW GAME")
#define modal_() (side == P_MENU || side == P_KEYS || side == P_UNSEEN || side == P_PAUSE || side == P_LETTERS || choosing || (!watching && !myturn))
#define HOPPED
static u32 boardsum(void) { u32 s = 1; int d, i; for (d = 0; d < 2; d++) for (i = 0; i < 240; i++) { if ((i & 15) == 15) continue; s = s * 33 + let[d][i]; if (!let[d][i]) { s = s * 33 + csc[d][i]; s = s * 33 + (crs[d][i] ^ crs[d][i] >> 13); } } return s; }
static Play want; static int haswant;
static void snap(u8 kind) { static Snap s; memset(&s, 0, sizeof s); s.magic = SNAP; s.size = sizeof s; s.kind = kind; s.you = watching && kind == 'T' ? 2 : you; s.level = watching && whose(G.n - 1) ? opt.level2 : opt.level; s.plies = plies; s.blanktry = blanktry; s.bagtry = bagtry; s.bagdone = bagdone; s.endtry = endtry_play; s.map = wmp_on; s.lex = opt.lex; s.style = style; s.mode = vid.mode; s.endlim = endlim; s.nseed = nseed; s.endrev = endrev; s.board = kind == 'T' ? boardsum() : 0; s.g = G; s.want = want; s.haswant = haswant; s.sim = sim; memcpy(s.arm, arm, sizeof(Play) * (ARMS < 16 ? ARMS : 16)); fwrite(&s, sizeof s, 1, lf); fflush(lf); }
#ifdef HOST
extern u8 sim_card[];
#define CARD(x, y) sim_card[(u32)(y) * vid.l->w + (x)]
#else
#define CARD(x, y) vid_ram[(u32)(y) * vid.l->w + (x)]
#endif
/* a picture for tools/raw2png.py: 256 colors, then a byte a pixel */
static void shot(const char *what) { const char *p = getenv("SHOTS"); char n[120]; FILE *f; u8 pal[768]; int i, x, y; static u8 row[1024]; if (!p || !*p) return; sprintf(n, "%s%d%c%s.RAW", p, vid.mode, vid.light ? 'L' : 'D', what); f = fopen(n, "wb"); if (!f) return; memset(pal, 0, 768); if (vid.bpp == 1) { pal[3] = pal[4] = pal[5] = 255; } else if (vid.bpp == 2) { static const u8 c[12] = {0, 0, 0, 85, 255, 255, 255, 85, 85, 255, 255, 255}; memcpy(pal, c, 12); } else { for (i = 0; i < 32; i++) vid_rgb(i, pal + 3 * i); if (vid.bpp == 8) { const u8 *c = dx_colors(vid.light); for (i = 0; i < DX_COUNT * 3; i++) pal[DX_FIRST * 3 + i] = c[i] * 255 / 63; c = dx_heat_colors(); for (i = 0; i < DX_HEATCOUNT * 3; i++) pal[DX_HEATFIRST * 3 + i] = c[i] * 255 / 63; } } fwrite(pal, 768, 1, f); for (y = 0; y < vid.l->h; y++) { for (x = 0; x < vid.l->w; x++) row[x] = vid.bpp == 8 ? CARD(x, y) : g_get(x, y); fwrite(row, vid.l->w, 1, f); } fclose(f);
#ifdef HOST
  if (vid.bpp == 8) { u32 diff = 0; for (y = 0; y < vid.l->h; y++) for (x = 0; x < vid.l->w; x++) if (!(x >= mx && x < mx + 17 && y >= my && y < my + 18) && !drag.on && sim_card[y * vid.l->w + x] != vid_ram[y * vid.l->w + x]) diff++; if (diff) BAD("%s: %u pixels on the card are not what they should be", what, diff) }
#endif
#if !defined HOST               /* is the card's memory what the copy in memory is? The pointer apart; a dragged tile is on the card alone */
  if (vid.bpp == 8 && !drag.on) { extern u32 vseek(u32 o, u32 *fit); extern u16 vpitch; u32 fit, diff = 0; __asm__ volatile("" : : : "memory"); _farsetsel(vsel); for (y = 0; y < vid.l->h; y++) for (x = 0; x < vid.l->w; x++) { u32 o = vseek((u32)y * vpitch + x, &fit); if (x >= mx && x < mx + 17 && y >= my && y < my + 18) continue; if (_farpeekb(vsel, o) != vid_ram[(u32)y * vid.l->w + x]) diff++; } if (diff) BAD("%s: %lu pixels on the card are not what they should be", what, (unsigned long)diff) }
#endif
  }
void robot_reading(void) { shot("READ"); }       /* main.c: when most of the words are read */
static void invariants(void) { int n = G.nbag, i, k; if (side == P_TITLE || !G.n) return; for (k = 0; k < 2; k++) for (i = 0; i < 27; i++) n += G.rack[k][i]; for (i = 0; i < G.n; i++) if (G.t[i].p.dir <= DOWN) n += G.t[i].p.n; if (n != 100 && style != 5) BAD("%d tiles in all", n) if (cut) { BAD("a text was cut: panel %d mode %d", side, vid.mode) cut = 0; } for (k = 0; k < np; k++) if (!used[pslot[k]] || slot[pslot[k]] != (ptile[k] & BLANK ? 0 : ptile[k])) BAD("tile %d of the draft is not the rack's", k) for (i = 0, k = 0; i < 7; i++) k += used[i] != 0; if (myturn && !choosing && k != np) BAD("%d places used, %d tiles laid", k, np) }
static int tabbed, seen, wantn = -1, tries, rstage, didmenu, didhop; static u8 wsq[7], wt[7]; static int wn;
static void choose(void) { int i; if (wantn == G.n) return; wantn = G.n; tries = 0; wanted = 10; generate(); want = top[rn(3) ? 0 : rn(ntop)]; if (!rn(30)) { memset(&want, 0, sizeof want); want.dir = PASS; } haswant = 1; wn = 0; if (want.dir <= DOWN) for (i = 0; i < want.len; i++) if (want.t[i]) { wsq[wn] = want.sq + (want.dir ? i * 16 : i); wt[wn++] = want.t[i]; } wanted = 1; }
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
#include "rwatch.h"
#include "rules.h"
/* the longest texts there can be, in every list: a picture of each, and cut must stay 0 */
static void longest(void) { extern s16 shown[2]; static const char *const w[6] = {"OXYPHENBUTAZONE", "DERMATOGLYPHICS", "HYPERMODERNISMS", "UNCOMFORTABLY", "MICROMINIATURES", "SWEETHEARTINGLY"}; static const char *const name[7] = {"LONGHIST", "LONGSUM", "LONGSIM", "LONGREV", "LONGHIS2", "LONGSUM2", "LONGSIM2"}; Best *b = best_of(12); int i, k, v;
  if (played) { side = P_TITLE; G.n = 0; key('q', MOD_CTRL); return; } played = games; memset(&G.t, 0, sizeof G.t); you = 0; watching = watch; G.turn = 0; G.n = 14; G.nbag = 7; G.timed = 1; G.score[0] = 1021; G.score[1] = 1108; G.left[0] = 1500; G.left[1] = -754; shown[0] = 1021; shown[1] = 1108;
  for (v = 0; v < 2; v++) {      /* once with real words, once with the widest letter fifteen times */
    for (i = 0; i < 6; i++) for (k = 0; w[i][k]; k++) { u8 s = (9 + i) << 4 | k; view[s] = whole[s] = v ? 'W' - 64 : w[i][k] - 64; }
    for (i = 0; i < 14; i++) { Play *p = &G.t[i].p; int r = i % 6; memset(p, 0, sizeof *p); G.t[i].rank = 1; p->score = i & 1 ? 999 : 104; p->eq = i & 1 ? -8 * 123 - 3 : 8 * 999 + 7; if (i == 12) p->dir = PASS; else if (i == 13) { p->dir = EXCHANGE; p->n = 7; for (k = 0; k < 7; k++) p->t[k] = k ? 23 : 0; } else if (i == 5 || i == 11) { p->dir = DOWN; p->sq = 0x9E; p->len = 6; p->n = 3; for (k = 0; k < 6; k += 2) p->t[k] = 23 | (k ? 0 : BLANK); } else { p->sq = (9 + r) << 4; p->len = strlen(w[r]); for (k = i > 5; k < p->len; k += 2) p->t[k] = view[p->sq + k] | (k > 11 ? BLANK : 0); }
      if (i < NBEST) b->p[i] = *p; G.j[i].w = 1000; G.j[i].how = J_DECIDED; G.j[i].p = 8 * 123 + 3; }
    b->n = NBEST; G.t[12].p = b->p[NBEST > 9 ? 9 : 0]; sim.n = 30000; sim.plies = 5; sim.arms = NBEST; sim.turn = 12; for (i = 0; i < NBEST; i++) { arm[i] = b->p[i]; sim.cnt[i] = 1000; sim.win[i] = i % 3 ? i * 21250UL : 250000UL; sim.eq[i] = (i & 1 ? -8 * 123 - 3 : i & 2 ? 8 * 65 : -8 * 999) * 1000L; }
    { Heat *h = heat_room(12); if (h) { memset(h, 0, sizeof *h); h->turn = 12; h->plies = 5; h->arms = NBEST; for (i = 0; i < NBEST; i++) { h->p[i] = arm[i]; h->cnt[i] = 1000; h->turns[i][4] = v ? 99 : 1000; for (k = 0; k < 135; k++) h->c[i][4][1][k] = v ? 99 - k / 2 : 1000 - 7 * k; } opt.heatply = 4; opt.heatseven = 1; } }      /* the longest line of its legend */
    /* the history first, with a board that can be: the tiles still to come are counted from it */ if (!v) memset(whole, 0, sizeof whole); for (k = 0; k < 15; k++) if (!v) whole[14 << 4 | k] = w[5][k] - 64; for (i = 0; !v && i < 12; i++) { Play *p = &G.t[i].p; if (i % 6 < 5) for (k = 0; k < p->len; k++) p->t[k] = view[p->sq + k]; }
    G.over = v; side = P_HIST; show_all(); show(); if (cut) { BAD("%s, mode %d: %d texts were cut", name[v * 4], vid.mode, cut) cut = 0; } shot(name[v * 4]); G.over = 0; memcpy(whole, view, sizeof whole);
    for (i = 0; i < 12 && i < NBEST; i++) G.t[i].p = b->p[i];
    for (i = 1; i < 4; i++) { static const u8 pn[4] = {P_HIST, P_SUM, P_MOVES, P_MOVES}; side = pn[i]; phase = 2; at = 12; best = i == 3 ? 10 : 1; if (i == 3) sim.n = 0; heat_look = i > 1; hl = i == 2 ? &arm[0] : 0; sum.nworst = 5; for (k = 0; k < 5; k++) { sum.worst[k] = k * 3; sum.count[k] = 14; } sum.w = 9999; sum.lost = 8 * 1234; np = bn = 0; show_all(); show(); if (cut) { BAD("%s, mode %d: %d texts were cut", name[i], vid.mode, cut) cut = 0; } if (!v || i < 3) shot(name[v * 4 + i]); } }
  { static const char *const b[5] = {"9D ", "PAS", "14B OXYPHENBUTAZONE", "14B OX(YPHEN)BUTAZONE", "15O WWWWWWWWWWWWWWW"}; static const u16 pts[5] = {0, 0, 999, 104, 104}; memset(whole, 0, sizeof whole); for (k = 0; k < 15; k++) whole[14 << 4 | k] = w[5][k] - 64; for (i = 0; i < 5; i++) { char n[12]; side = P_HIST; myturn = 1; strcpy(box, b[i]); bn = strlen(box); np = pts[i] != 0; psq[0] = pv.sq = 0; ptile[0] = 1; pslot[0] = 0; pvr = OK; pv.score = pts[i]; show_all(); show(); if (cut) { BAD("move box '%s', mode %d: cut", b[i], vid.mode) cut = 0; } sprintf(n, "BOX%d", i); shot(n); } np = bn = 0; box[0] = 0; myturn = 0; }
  heat_look = 0; hl = 0; opt.heatply = opt.heatseven = 0; SAY("the longest plays looked at\n") side = P_TITLE; G.n = 0; key('q', MOD_CTRL); }
static u8 lastp = 99; static u32 waited; static int simturn;
#ifdef HOST
/* now and then: is the picture, drawn change by change, what a complete drawing gives? */
static void redrawn(void) { static u8 a[1024 * 768]; int x, y, n = 0, x0 = 9999, y0 = 0; if (rand() % 6) return; show(); for (y = 0; y < vid.l->h; y++) for (x = 0; x < vid.l->w; x++) a[y * vid.l->w + x] = vid.bpp == 8 ? CARD(x, y) : g_get(x, y); show_all(); show();
  for (y = 0; y < vid.l->h; y++) for (x = 0; x < vid.l->w; x++) if (a[y * vid.l->w + x] != (vid.bpp == 8 ? CARD(x, y) : g_get(x, y)) && !(in_mouse && x >= mx - 1 && x < mx + 18 && y >= my && y < my + 18)) { if (!n++) { x0 = x; y0 = y; } } if (n) BAD("panel %d, mode %d: %d pixels are not what a full drawing gives, first %d %d", side, vid.mode, n, x0, y0) }
#else
#define redrawn()
#endif
#include "heatrobot.h"
#include "styledrobot.h"
static void decide(void) { if (!swstep && side == P_MENU && mtitle && mtitle[0] == 'O' && mtitle[1] == 'P') { shot("OPTIONS"); key(KEY_ESC, 0); return; } if (side != lastp) { lastp = side; tries = 0; } invariants(); redrawn(); if (switching()) return; if (style == 7) { if (side == P_TITLE && !played) key(msel == TITLE0 ? KEY_ENTER : KEY_UP, 0); else oddplays(); return; } if (style == 5) { rules(); return; } if (style == 6) { if (side == P_TITLE && !played) key(msel == TITLE0 ? KEY_ENTER : KEY_UP, 0); else longest(); return; } if (style == 4) { fuzz(); return; }
  if (side == P_TITLE) { static int shots; if (!shots) { shots = 1; shot("TITLE"); } seen = 0; wantn = -1; rstage = 0; tabbed = 0; didmenu = 0; tries++; if (env("RESUME", 0) && item("GO ON") == 0 && played < games) { SAY("going on with the last game\n") if (style == 2) hit(REG_ITEM, 0, 0); else key(msel == 0 ? KEY_ENTER : KEY_UP, 0); return; } if (tries > 100) { BAD("lost in the title") exit(1); } if (played >= games) { if (style == 2) press(item("LEAVE")); else key('q', MOD_CTRL); return; } if (rwatch_title()) return; if (opt.level != wlevel) { press(TITLE0 + 2); return; } if (opt.clk != wclock) { press(TITLE0 + (watch ? 5 : 4)); return; } press(TITLE0); return; }
  if (side == P_MENU && mn == 2 && (played >= games || rstage > 5)) { if (style == 2) hit(REG_ITEM, 1, 0); else key(msel == 1 ? KEY_ENTER : KEY_DOWN, 0); return; }
  if (rstage == 55 && side == P_KEYS) { heatplay(); return; }
  if (side == P_KEYS || side == P_UNSEEN || side == P_PAUSE) { static u8 p; if (watching && side == P_UNSEEN && !p) { p = 1; shot("UNSEEN"); } does(side == P_PAUSE ? KEY_ENTER : KEY_ESC, 0); return; }
  if (!G.over && !watching) new_turns(); if (rwatch_new()) return; if (G.over) { new_turns(); if (side == P_SUM) { if (phase == 2 && !rstage) rstage = 1; if (phase == 0) { if (!rstage) { rstage = 1; snap('E'); shot("OVER"); } does(KEY_ENTER, 0); return; } if (phase == 1) return; if (rstage == 1) { if (watching && you != tabbed) BAD("the summary is of side %d", you) snap('R'); rstage = 2; waited = now_ms(); } if (rstage == 2) { int i, k = 0; for (i = 0; i < G.n; i++) if (whose(i) == you && G.j[i].how != J_SOLVED && G.j[i].n < judgeto) k++; if (k && now_ms() - waited < 900000UL) return; if (k) BAD("%d turns still without %d samples", k, judgeto) snap('J'); { int t; for (t = 0; t < G.n; t++) heatwrite(t); } shot("REVIEW"); rstage = 3; if (style == 2) hit(REG_ITEM, 0, 0); else key(KEY_ENTER, 0); return; } if (watching && rstage == 55 && !tabbed) { tabbed = 1; rstage = 1; does(KEY_TAB, 0); return; } rstage = 6; if (played < games) { played++; SAY("game %d: %d turns, %d - %d\n", played, G.n, G.score[you], G.score[1 - you]) } does('n', MOD_CTRL); return; }
    if (rstage == 55 && side == P_MENU) { heatplay(); return; }
    if (side == P_MOVES) { static int steps_; if (rstage == 3) { rstage = 4; steps_ = 0; if (env("SIMTIME", 9) < 5) opt.simtime = env("SIMTIME", 0); simturn = G.n > 4 ? 2 + (int)rn(G.n - 4) : 0; simturn = env("SIMTURN", simturn); } if (rstage == 4) { if (at != simturn && steps_++ < 100) { does(KEY_RIGHT, 0); return; } if (!G.t[at].rank) { does(KEY_ENTER, 0); return; } if (!simming) { does('m', MOD_CTRL); rstage = 5; waited = now_ms(); } return; } if (rstage == 5) { if (!simming && !simdone && sim.n && sim.n < samples && now_ms() - waited < 600000UL) { if (!more_) { more_ = 1; shot("STOPPED"); does(',', MOD_CTRL); return; } does('m', MOD_CTRL); more_++; return; } if (simming && sim.n < samples && now_ms() - waited < 600000UL) return; if (best == 0) { if (style == 2) { order(); hit(REG_ITEM, ord[0], 0); } else key(KEY_DOWN, 0); return; } shot("SIM"); { int p, last = 9999, v, m; order(); for (p = 0; p < best_of(at)->n; p++) { for (m = 0; m + 1 < sim.arms && !same_play(&best_of(at)->p[ord[p] - 1], &arm[m]); m++) ; v = sim.cnt[m] ? (int)(sim.win[m] * 4 / sim.cnt[m]) : 0; if (v > last) BAD("the list is not in order at %d: %d after %d", p, v, last) last = v; } } if (simming) { does('m', MOD_CTRL); } snap('S'); rstage = 55; return; } if (rstage == 55) { if (heatplay()) return; rstage = 56; } if (rstage == 56) { does(KEY_ESC, 0); return; } } return; }
  if (watching) { rwatch_play(); return; } new_turns(); if (!myturn) return; if (viewn != 255) { does('f', MOD_CTRL); return; }
  if (side == P_HIST && !np && !bn && !choosing && didmenu != G.n) { didmenu = G.n; if (G.n >= 10 && G.n < 12) { shot("GAME"); if (hit(REG_KEY, KEY_F10, 0)) { ev(IN_NONE, 2, 0, 0, 0); key(KEY_ESC, 0); return; } } if (style != 2 && !rn(6)) { static const u8 x[6] = {'j', 'k', KEY_LEFT, KEY_RIGHT, 'b', 'p'}; key(x[rn(6)], MOD_CTRL); return; } if (hop && G.n % 4 < 2) { u8 m; do m = rn(8); while (!(vid.modes >> m & 1)); mode_try(m); return; } if (style == 2 && G.n && !rn(4)) { hit(REG_ITEM, G.n - 1, 0); return; } }
  choose(); if (np == 2 && side == P_HIST && G.n >= 8 && G.n < 10) { static int d = -1; if (d != played) { d = played; shot("LAID"); } } enter_play(); }
static void begin(void) { const char *n = getenv("LOG"); began = 1; style = env("STYLE", 0); games = env("GAMES", 1); samples = env("SAMPLES", 20); judgeto = env("JUDGE", 25); hop = env("HOP", 0); wlevel = env("WLEVEL", 0); wclock = env("WCLOCK", 0); rwatch_begin(); if (env("PLIES", 0)) plies = opt.plies = env("PLIES", 0); rx = env("SEED", 1) * 2654435761u + style + 1; tf = fopen("ROBOT.OUT", "w"); lf = fopen(n && *n ? n : "ROBOT.LOG", "wb"); if (!tf || !lf) exit(3); SAY("%s, style %d, mode %d, word map %d, %d points on the card's side\n", lexlist[opt.lex], style, vid.mode, wmp_on, vid.modes) styled_begin(); }
u8 in_ready(void) { if (!began) return 0; return qh != qt && q[qh].type != IN_NONE; }
extern u8 loading;
u8 in_get(Event *e) { static u32 loops; if (loading) return 0; if (!began) begin(); { static u8 seen; if (drag.on && !drag.tile && !seen) { seen = 1; shot("LOOSE"); } }
#ifndef HOST
  if (bioskeys) { if (in_real(e)) { bioskeys = 0; return 1; } if (++loops < 100000) return 0; BAD("a key was lost") bioskeys = 0; }
#endif
  if (qh == qt) { if (phase != 1 || side != P_SUM) loops++; decide(); if (qh == qt) return 0; } loops = 0; *e = q[qh]; qh = (qh + 1) % 600; if (e->type == IN_NONE) { if (e->key == 2) shot("MENU"); return 0; }
#ifndef HOST
  if (e->type == IN_KEY && stuff(e->key, e->mods)) { bioskeys = 1; return 0; }
#endif
  if (e->type != IN_KEY) { mx = e->x; my = e->y; } return 1; }
int robot_end(void) { if (!tf) return 1; rwatch_end(); heatend(); if (sw) SAY("plays switched %d times\n", swdone) SAY("%d games, %d wrong; %s\nEND\n", played, bad, wmp_on ? "word map" : "word graph") fclose(tf); fclose(lf); return bad != 0; }
