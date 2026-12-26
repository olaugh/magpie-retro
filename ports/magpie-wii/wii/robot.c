/* A person for the tests (tools/robot.sh): it sees what the panel shows and answers as a hand does. What it wants to do waits in a queue that the picture's interrupt plays out, a few pictures a state: into the pad's own path (sys.c,
   robot_keys), or as a line of text to the emulator, "@R" or "@E", whose remote then does it, so that all goes through the Bluetooth module and bt.c as a real one's. By the seed it has a GameCube pad, a remote that points (tiles are
   dragged, the panel is clicked), one held sideways, or a Classic Controller. It plays its games with the engine's best play, with tiles taken back, exchanges, looks at the pages, and goes through the review; and it checks that what was
   played is what it meant. A line for each play and game, BAD lines for what is wrong, at the end the texts that did not fit */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hw.h"
#include "app.h"
#include "sim.h"
#include "../screen/vid.h"
#include "input.h"
#include "pad.h"
#include "bt.h"
#include "t3.h"
#include "ios.h"
enum { D_PAD, D_POINT, D_SIDE, D_CLASSIC }; static u8 dev; static u32 dragged, clicked;
#define DRAG(s, sq) (0x20000 | (u32)(s) << 8 | (sq))
#define CLICK(i) (0x40000 | (i))
#define SLOTC(i) (0x80000 | (i))
#define WIIM (dev == D_POINT || dev == D_SIDE)
static u8 regof(u8 kind, u8 val) { u8 i; for (i = 0; i < nregs; i++) if (regs[i].kind == kind && regs[i].val == val) return i; return 255; }
u32 robot_seed = 1; static u32 rx = 1, bads, games, want_games = 1, presses, turns, laid, exch, chorded, backs; extern u8 myturn, choosing;
static u32 R(u32 n) { rx ^= rx << 13; rx ^= rx >> 17; rx ^= rx << 5; return rx % n; }
#define BAD(...) { bads++; out("BAD game %u turn %d: ", (int)games, G.n); out(__VA_ARGS__); }
#define X B_A                   /* the PlayStation's names, from the robot there */
#define O B_B
#define T B_Y
#define RT B_R
#define TURNKEY (robot_seed & 1 || WIIM ? B_X : B_L)
static u8 going; static Play plan; static u8 have = 255, way, moved, mark, idle_, seen, steps_, shown_; static u16 stuck; static u32 t_rev;
static const u32 chb[7] = {B_CL, B_CU, B_CD, B_CR, B_B, B_A, B_X};
#define CH(i) (0x10000 | RT | chb[i])
static u8 find(u8 t, u8 marked) { u8 i; for (i = 0; i < 7; i++) if (slot[i] == t && !used[i] && !(marked && (rmark >> i & 1))) return i; return 255; }
static u32 to_item(u8 want) { u8 r = dev == D_POINT && R(4) ? regof(REG_ITEM, want) : 255; if (r != 255) return CLICK(r); return msel == want ? X : msel < want ? B_DOWN : B_UP; }
static u32 letter_at; static u8 lt;
static u8 want_np = 255; static u16 long_; static u32 longs, cleared;     /* tiles that must lie there at the next look; the next press is held so many ms */
static u32 think(void) { u8 i, k, s, t; u8 sq;
  { static u16 n0; if (G.n != n0) { if (watching && G.n < n0) seen = 0; n0 = G.n; stuck = 0; } }
  if (stuck++ > (!myturn && side == P_HIST ? 50000 : 4000)) {     BAD("stuck: side %d np %d held %d cur %02x, %s, line %d, %s", side, np, held, cur, mtitle ? mtitle : "", msel, mitem[0] ? mitem[0] : "") stuck = 0; leave = 2; return 0; }
  if (side == P_TITLE) return to_item(mitem[0][0] == 'T' ? 1 : mitem[0][0] == 'G' && !going ? 1 : 0);
  if (side == P_LETTERS) { k = lt; if (dev == D_POINT && (i = regof(REG_ITEM, k)) != 255) return CLICK(i); if (letterpick == k) return X; return letterpick / 6 != k / 6 && letterpick % 6 == k % 6 ? B_DOWN : B_RIGHT; }
  if (side == P_UNSEEN || side == P_KEYS) return O;
  if (side == P_HIST && viewn != 255) { if (R(4)) return WIIM ? B_LEFT : B_L; return O; }
  if (side == P_MENU) { if (mtitle[0] == 'N') return to_item(0); if (mitem[0][0] == 'N') return to_item(1); if (mtitle[0] == 'H') return O; if (mtitle[0] == 'O') { if (!shown_) { shown_ = 1; return B_UP; } return O; } if (side == P_MENU && phase == 2 && G.over) { if (games >= want_games) { leave = 2; return 0; } return to_item(2); } if (seen == 2) { if (msel == 3) seen = 3; return to_item(3); } if (have == G.n && plan.dir == EXCHANGE) return to_item(1); if (have == G.n && plan.dir == PASS) return to_item(2); return O; }
  if (side == P_SUM) { have = 255; if (phase == 0) return X; if (phase == 1) return 0; if (seen < 10) { if (msel < sum.nworst && R(2)) return B_DOWN; seen = 10; steps_ = 0; t_rev = now_ms(); return X; }
    if (seen == 10) { seen = 11; games++; out("game %u: %d : %d, %d turns, stuck %u", (int)games, G.score[you], G.score[1 - you], G.n, stuck); } return B_START; }
  if (side == P_MOVES) { stuck = 0; if (simming) { if (sim.n < 30) return 0; return R(2) ? X : T; } if (steps_++ > 40) return O; switch (R(6)) { case 0: return X; case 1: return B_UP; case 2: return B_DOWN; case 3: return WIIM ? B_LEFT : B_L; case 4: return WIIM ? B_RIGHT : B_R; default: return !G.t[at].bag ? B_X : B_RIGHT; } }
  if (!myturn || side != P_HIST) return 0;
  if (have != G.n) { if (np) { BAD("tiles laid before the turn") } if (have != 255 && G.n >= 2 && have == G.n - 2 && !same_play(&G.t[have].p, &plan)) BAD("another play was made than was meant") if (have != 255 && have == G.n - 2 && G.t[have].p.score != plan.score) BAD("score") stuck = 0; have = G.n; turns++; wanted = 1; generate(); plan = top[0]; if (inbag >= 7 && plan.dir <= DOWN && !R(9)) { for (i = 0; i < 7 && i < 3; i++) plan.t[i] = G.t[G.n].rack[0], plan.t[i] = slot[i]; plan.dir = EXCHANGE; plan.n = plan.len = 3; plan.sq = 0; plan.score = 0; } way = dev == D_POINT ? R(4) : WIIM ? 0 : R(3); moved = 0; mark = R(3) == 0; if (seen < 10) seen = R(8); else seen = 0; }
  if (seen == 1) { seen = 4; return WIIM ? 0 : B_CD; } if (seen == 2 && G.n > 1) return B_START; if (seen == 5) { seen = 4; return B_Z; }
  if (plan.dir == PASS && !choosing) return B_START;
  if (plan.dir == EXCHANGE) { if (!choosing) return B_START; { u8 need[27], n = 0; memset(need, 0, 27); for (i = 0; i < plan.n; i++) need[plan.t[i]]++; for (i = 0; i < 7; i++) if (rmark >> i & 1) { need[slot[i]]--; n++; } if (n == plan.n) { exch++; return T; } for (i = 0; i < 7; i++) if (!(rmark >> i & 1) && slot[i] != 255 && need[slot[i]] && need[slot[i]] < 8) break; if (dev == D_POINT) return SLOTC(i); if (way) return CH(i); return held == i ? X : B_RIGHT; } }
  if (chord) return 0;
  if (want_np != 255) { if (np != want_np) BAD("%d tiles lie there, not %d", np, want_np) want_np = 255; }
  /* the first tile not laid yet */
  for (i = 0, sq = plan.sq; i < plan.len; i++, sq += plan.dir ? 16 : 1) { if (!(t = plan.t[i])) continue; for (k = 0; k < np && psq[k] != sq; k++) ; if (k == np) break; }
  if (i == plan.len) { if (mark == 1 && np) { mark = 2; backs++; if (held == 255 && R(2)) { long_ = 800; want_np = 0; cleared++; } return O; } if (pvr != OK || pv.score != plan.score) BAD("the move laid is not what was meant: %d, %d points for %d", pvr, pv.score, plan.score) return T; }
  if (dev == D_POINT && way) { k = t & BLANK ? 0 : t; lt = (t & 31) - 1; s = find(k, 0); if (s == 255) { BAD("tile %d is not on the rack", k) leave = 2; return 0; } laid++; want_np = np + 1; if (way == 3 && k) { if (held == s) { want_np = 255; return DRAG(255, sq); } laid--; want_np = 255; return held == 255 ? SLOTC(s) : O; } if (held != 255) { laid--; want_np = 255; return O; } dragged++; return DRAG(s, sq); }
  if (held != 255 && !used[held] && cur == sq) { s = held; k = t & BLANK ? 0 : t; lt = (t & 31) - 1; if (slot[s] == k) { laid++; return X; } return R(5) ? B_RIGHT : B_LEFT; }
  if (held != 255) return O;
  if (cur != sq) { u8 a = (cur & 15) != (sq & 15), b = (cur >> 4) != (sq >> 4); if (!R(12)) return B_LEFT << R(4); if (a && (!b || R(2))) return (cur & 15) < (sq & 15) ? B_RIGHT : B_LEFT; return (cur >> 4) < (sq >> 4) ? B_DOWN : B_UP; }
  if (tarrow != plan.dir + 1) return TURNKEY;
  k = t & BLANK ? 0 : t; lt = (t & 31) - 1; s = find(k, 0); if (s == 255) { BAD("tile %d is not on the rack", k) leave = 2; return 0; }
  if (way) { laid++; chorded++; want_np = np + 1; if (!R(4)) { long_ = 800; longs++; } return CH(s); } return X; }
/* a press, then all let go; a chord: R first. Some are held for longer than it takes to take all tiles back */
typedef struct { u32 k; s16 x, y; } St; static St kq[1024]; static volatile u16 kin, kout; static s16 hx = -1, hy, hroll;    /* where the hand points, in ten thousandths of the picture; -1 nowhere */
static void state(u32 k, u16 n) { St s; s.k = k; s.x = hx; s.y = hy; while (n--) { while (((kin + 1) & 1023) == kout) ; kq[kin] = s; kin = (kin + 1) & 1023; } }
#define T(a, b) if (k & (a)) o |= (b);
static u16 toremote(u32 k) { u16 o = 0; if (dev == D_POINT) { T(B_LEFT, W_LEFT) T(B_RIGHT, W_RIGHT) T(B_UP, W_UP) T(B_DOWN, W_DOWN) T(B_A, W_A) T(B_B, W_B) T(B_X, W_1) T(B_Y, W_2) } else { T(B_LEFT, W_UP) T(B_RIGHT, W_DOWN) T(B_UP, W_RIGHT) T(B_DOWN, W_LEFT) T(B_A, W_2) T(B_B, W_1) T(B_X, W_B) T(B_Y, W_A) } T(B_Z, W_MINUS) T(B_START, W_PLUS) return o; }
static u16 toclassic(u32 k) { u16 o = 0; T(B_RIGHT, 0x8000) T(B_DOWN, 0x4000) T(B_L, robot_seed & 8 ? 0x2000 : 0x80) T(B_Z, 0x1000) T(B_START, 0x0400) T(B_R, robot_seed & 8 ? 0x0200 : 4) T(B_B, 0x40) T(B_Y, 0x20) T(B_A, 0x10) T(B_X, 8) T(B_LEFT, 2) T(B_UP, 1) return o; }
u16 robot_keys(void) { static St s, was = {~0u, -2, -2}; if (kin != kout) { s = kq[kout]; kout = (kout + 1) & 1023; } if (dev == D_PAD) return s.k; if (s.k != was.k || s.x != was.x || s.y != was.y) { was = s; if (dev == D_CLASSIC) out("@E 2 %x %d %d", toclassic(s.k), s.k & B_CL ? -100 : s.k & B_CR ? 100 : 0, s.k & B_CU ? 100 : s.k & B_CD ? -100 : 0); else out("@R %x %d %d %d", toremote(s.k), s.x, s.y, hroll); } return 0; }
/* the hand goes to a place of the picture, in units: on a slightly bent way, and then it comes to rest */
static void hand(float x, float y, u32 k) { s16 x1 = x / geo.ww * 10000, y1 = y * 10000 / 480, x0 = hx < 0 ? 5000 : hx, y0 = hy; u8 n = 4 + R(8), i; if (dev != D_POINT) return; for (i = 1; i <= n; i++) { hx = x0 + (s32)(x1 - x0) * i / n; hy = y0 + (s32)(y1 - y0) * i / n + (i * (n - i)) * 4; if (hx < 0) hx = 0; state(k, 1); } hx = x1; hy = y1; state(k, 14); }
static void on_slot(u8 i, u32 k) { hand(geo.rx + i * geo.rp + geo.rw * .5f + (s32)R(16) - 8, geo.ry + geo.rh * .5f + (s32)R(12) - 6, k); }
u8 robot_wants(void) { u32 b; extern u8 test_cfg[]; static u32 f; u8 h = dev == D_PAD ? 2 : 3; if (kin != kout || fields - f < (dev == D_PAD ? 2 : 5)) return 0; f = fields; b = think(); f = fields; if (robot_seed & 0x1000 && b) out("press %lx side %d title %s line %d", b, side, mtitle ? mtitle : "", msel); if (!b) return 0; presses++; if (dev == D_POINT) hroll = (s32)R(60) - 30;
  if (b & 0x20000) { u8 s = b >> 8 & 255, sq = b; if (s < 7) { on_slot(s, 0); state(B_A, 3); } hand(geo.bx + ((sq & 15) + .5f) * geo.sq + (s32)R(12) - 6, geo.by + ((sq >> 4) + .5f) * geo.sq + (s32)R(12) - 6, s < 7 ? B_A : 0); if (s == 255) state(B_A, 3); state(0, 3); return 1; }
  if (b & 0x80000) { on_slot(b, 0); state(B_A, 3); state(0, 3); return 1; }
  if (b & 0x40000) { Region r = regs[(u8)b]; clicked++; hand((geo.px + r.x - 712 + r.w * .3f) / geo.ux, geo.py + r.y + r.h * .5f, 0); state(B_A, 3); state(0, 3); return 1; }
  if (dev == D_POINT && b == B_A && hx >= 0) { hx = -1; state(0, 16); }         /* with the pointer on the screen A is a click */
  if (b & 0x10000) { state(RT, h); state((b & 0xFFFF) | RT, long_ ? long_ * 3 / 50 : h); state(RT, h); } else state(b, long_ ? long_ * 3 / 50 : h); state(0, h); long_ = 0; return 1; }
/* CFG, the file ROBOT: SEED GAMES LEXICON WATCH CLOCK LEVEL LEVEL2, the last two 9 for "by the seed" */
void robot_start(void) { static char b[64] ALIGN32; const RomFile *f = rom_file("ROBOT"); u32 v[7] = {1, 1, 0, 0, 0, 9, 9}; u8 i, n = 0; if (f) { cd_read(b, f->at, 64); b[63] = 0; for (i = 0; b[i] && n < 7; n++) { v[n] = 0; while (b[i] >= '0' && b[i] <= '9') v[n] = v[n] * 10 + b[i++] - '0'; while (b[i] == ' ' || b[i] == 10) i++; } } robot_seed = v[0]; want_games = v[1]; opt.lex = v[2]; opt.watch = v[3]; opt.clk = v[4]; opt.level = v[5] < NLEVEL ? v[5] : robot_seed % NLEVEL; opt.level2 = v[6] < NLEVEL ? v[6] : (robot_seed + 3) % NLEVEL; rx = robot_seed * 2654435761u + 1; dev = robot_seed % 4; { u32 t = now_ms(); while (dev && bt_state && rem[0].on != 2 && now_ms() - t < 5000) ; if (dev && rem[0].on != 2) BAD("no remote") } if (dev == D_CLASSIC) out("@E 2 0 0 0"); if (dev == D_SIDE) out("@L 80 0 60"); opt.mode = robot_seed % 3; opt.clk = v[4]; mode_try(0); opt.light = robot_seed >> 1 & 1; opt.flat = (robot_seed & 7) == 4; opt.styled = robot_seed & 1; opt.steady = robot_seed % 5 == 4; opt.still = robot_seed % 3 == 2; opt.think = robot_seed & 1; out("robot: seed %lu, with %s, levels %d %d, clock %d, light %d flat %d", (unsigned long)robot_seed, (const char *[]){"a pad", "the pointer", "a remote sideways", "a classic controller"}[dev], opt.level, opt.level2, opt.clk, opt.light, opt.flat); }
void robot_end(void) { out("robot: %u games, %u of its turns, %u tiles laid (%u with R held), %u exchanges, %u presses, %u dragged, %u clicks, %u tiles laid with a long press, %u times all taken back, %u texts cut, %u BAD, %u KB of memory left", (int)games, (int)turns, (int)laid, (int)chorded, (int)exch, (int)presses, (int)dragged, (int)clicked, (int)longs, (int)cleared, cut, (int)bads, (int)(room_left() >> 10)); out("END"); for (;;) ; }
u8 robot_stays(void) { return 0; } void robot_sim(u8 a, u8 n) { }
/* every play for tools/checkgame.py: number, who (1: a level that must play what the robot's or its own rule says is best), rack, place, tiles, score, what the solver said, the clocks */
void robot_turn(void) { const Turn *t = &G.t[G.n - 1]; char r[16], w[40]; u8 i, k = 0; const Play *p = &t->p; static u8 one; if (G.n == 1) one = 1 - G.turn; if (G.n == 1) out("GAME %s", lexlist[opt.lex]); for (i = 0; i < 7; i++) if (t->rack[i] != 255) r[k++] = t->rack[i] ? 64 + t->rack[i] : '?'; r[k] = 0; for (i = k = 0; i < (p->dir == EXCHANGE ? p->n : p->len); i++) w[k++] = !p->t[i] ? p->dir == EXCHANGE ? '?' : '.' : (p->t[i] & BLANK ? 96 : 64) + (p->t[i] & 31); w[k] = 0; if (!k) strcpy(w, "-"); out("T %d %d %s %02x %d %s %d %d %d %d %d", G.n - 1, (G.n - 1 + one) & 1, r, p->sq, p->dir, w, p->score, watching ? 2 : have == G.n - 1, G.left[0], G.left[1], t->bag); if (G.over) out("OVER %d %d last %d %d timed %d left %d %d", G.score[0], G.score[1], G.last[0], G.last[1], G.timed, G.left[0], G.left[1]); }
