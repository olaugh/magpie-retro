/* A person for the tests, from magpie-psx/psx/robot.c: it sees what the panel shows and answers with the buttons only. What it wants to press waits in a queue that the picture's interrupt plays into the pad's own path (jag.c, pad_read),
   so the program gets it as it gets a hand's. It plays its games with the engine's best play, by both ways of laying tiles, with tiles taken back, exchanges, looks at the pages, and goes through the review; and it checks that what was
   played is what it meant. The driver puts seed, games, list, watching into robot_v and then 1 into robot_go. A line for each game, BAD lines for what is wrong, at the end how many texts did not fit */
#include <string.h>
#include "hw.h"
#include "app.h"
#include "sim.h"
#include "../screen/vid.h"
#include "input.h"
#include "pad.h"
extern void out(const char *f, ...);
u32 robot_seed = 1; static u32 rx = 1, bads, games, want_games = 1, presses, turns, laid, exch, chorded, backs; extern u8 myturn, choosing;
static u32 R(u32 n) { rx ^= rx << 13; rx ^= rx >> 17; rx ^= rx << 5; return rx % n; }
#define BAD(...) { bads++; out("BAD game %u turn %d: ", (int)games, G.n); out(__VA_ARGS__); out("\n"); }
#define X B_A
#define O B_B
#define T B_C
static u8 going; static Play plan; static u8 have = 255, way, moved, mark, idle_, seen, steps_, shown_; static u16 stuck; static u32 t_rev;
static const u32 chb[7] = {B_1, B_2, B_3, B_4, B_5, B_6, B_7};
#define CH(i) chb[i]
static u8 find(u8 t, u8 marked) { u8 i; for (i = 0; i < 7; i++) if (slot[i] == t && !used[i] && !(marked && (rmark >> i & 1))) return i; return 255; }
static u32 to_item(u8 want) { return msel == want ? X : msel < want ? B_DOWN : B_UP; }
static u32 letter_at; static u8 lt;
static u8 want_np = 255; static u16 long_; static u32 longs, cleared;     /* tiles that must lie there at the next look; the next press is held so many ms */
static u32 think(void) { u8 i, k, s, t; u8 sq;
  { static u16 n0; if (G.n != n0) { if (watching && G.n < n0) seen = 0; n0 = G.n; if (watching) stuck = 0; } }
  if (stuck++ > 4000) { BAD("stuck: side %d np %d held %d cur %02x", side, np, held, cur) stuck = 0; leave = 2; return 0; }
  if (side == P_TITLE) return to_item(mitem[0][0] == 'G' && !going ? 1 : 0);
  if (side == P_LETTERS) { k = lt; if (letterpick == k) return X; return letterpick / 6 != k / 6 && letterpick % 6 == k % 6 ? B_DOWN : B_RIGHT; }
  if (side == P_UNSEEN || side == P_KEYS) return O;
  if (side == P_HIST && viewn != 255) { if (R(4)) return B_STAR; return O; }
  if (side == P_MENU) { if (mtitle[0] == 'N') return to_item(0); if (mitem[0][0] == 'N') return to_item(1); if (mtitle[0] == 'H') return O; if (mtitle[0] == 'O') { if (!shown_) { shown_ = 1; return B_UP; } return O; } if (side == P_MENU && phase == 2 && G.over) { if (games >= want_games) { leave = 2; return 0; } return to_item(2); } if (seen == 2) { if (msel == 3) seen = 3; return to_item(3); } if (have == G.n && plan.dir == EXCHANGE) return to_item(1); if (have == G.n && plan.dir == PASS) return to_item(2); return O; }
  if (side == P_SUM) { have = 255; if (phase == 0) return X; if (phase == 1) return 0; if (seen < 10) { if (msel < sum.nworst && R(2)) return B_DOWN; seen = 10; steps_ = 0; t_rev = now_ms(); return X; }
    if (seen == 10) { seen = 11; games++; out("game %u: %d : %d, %d turns, stuck %u\n", (int)games, G.score[you], G.score[1 - you], G.n, stuck); } return B_OPTION; }
  if (side == P_MOVES) { stuck = 0; if (simming) { if (sim.n < 30) return 0; return R(2) ? X : T; } if (steps_++ > 40) return O; switch (R(6)) { case 0: return X; case 1: return B_UP; case 2: return B_DOWN; case 3: return B_STAR; case 4: return B_HASH; default: return !G.t[at].bag ? B_0 : B_RIGHT; } }
  if (!myturn || side != P_HIST) return 0;
  if (have != G.n) { if (np) { BAD("tiles laid before the turn") } if (have != 255 && G.n >= 2 && have == G.n - 2 && !same_play(&G.t[have].p, &plan)) BAD("another play was made than was meant") if (have != 255 && have == G.n - 2 && G.t[have].p.score != plan.score) BAD("score") stuck = 0; have = G.n; turns++; wanted = 1; generate(); plan = top[0]; if (inbag >= 7 && plan.dir <= DOWN && !R(9)) { for (i = 0; i < 7 && i < 3; i++) plan.t[i] = G.t[G.n].rack[0], plan.t[i] = slot[i]; plan.dir = EXCHANGE; plan.n = plan.len = 3; plan.sq = 0; plan.score = 0; } way = R(3); moved = 0; mark = R(3) == 0; if (seen < 10) seen = R(8); else seen = 0; }
  if (seen == 1) { seen = 4; return B_9; } if (seen == 2 && G.n > 1) return B_OPTION; if (seen == 5) { seen = 4; return B_8; }
  if (plan.dir == PASS && !choosing) return B_OPTION;
  if (plan.dir == EXCHANGE) { if (!choosing) return B_OPTION; { u8 need[27], n = 0; memset(need, 0, 27); for (i = 0; i < plan.n; i++) need[plan.t[i]]++; for (i = 0; i < 7; i++) if (rmark >> i & 1) { need[slot[i]]--; n++; } if (n == plan.n) { exch++; return T; } for (i = 0; i < 7; i++) if (!(rmark >> i & 1) && slot[i] != 255 && need[slot[i]] && need[slot[i]] < 8) break; if (way) return CH(i); return held == i ? X : B_RIGHT; } }
  if (want_np != 255) { if (np != want_np) BAD("%d tiles lie there, not %d", np, want_np) want_np = 255; }
  /* the first tile not laid yet */
  for (i = 0, sq = plan.sq; i < plan.len; i++, sq += plan.dir ? 16 : 1) { if (!(t = plan.t[i])) continue; for (k = 0; k < np && psq[k] != sq; k++) ; if (k == np) break; }
  if (i == plan.len) { if (mark == 1 && np) { mark = 2; backs++; if (held == 255 && R(2)) { long_ = 800; want_np = 0; cleared++; } return O; } if (pvr != OK || pv.score != plan.score) BAD("the move laid is not what was meant: %d, %d points for %d", pvr, pv.score, plan.score) return T; }
  if (held != 255 && !used[held] && cur == sq) { s = held; k = t & BLANK ? 0 : t; lt = (t & 31) - 1; if (slot[s] == k) { laid++; return X; } return R(5) ? B_RIGHT : B_LEFT; }
  if (held != 255) return O;
  if (cur != sq) { u8 a = (cur & 15) != (sq & 15), b = (cur >> 4) != (sq >> 4); if (!R(12)) return B_UP << R(4); if (a && (!b || R(2))) return (cur & 15) < (sq & 15) ? B_RIGHT : B_LEFT; return (cur >> 4) < (sq >> 4) ? B_DOWN : B_UP; }
  if (tarrow != plan.dir + 1) return np || R(2) ? B_0 : B_C;
  k = t & BLANK ? 0 : t; lt = (t & 31) - 1; s = find(k, 0); if (s == 255) { BAD("tile %d is not on the rack", k) leave = 2; return 0; }
  if (way) { laid++; chorded++; want_np = np + 1; if (!R(4)) { long_ = 800; longs++; } return CH(s); } return X; }
/* a press, then all let go. Some are held for longer than it takes to take all tiles back */
static u32 kq[256]; static volatile u8 kin, kout; static void state(u32 k, u16 n) { while (n--) { while ((u8)(kin + 1) == kout) ; kq[kin] = k; kin++; } }
u32 robot_keys(void) { static u32 k; if (kin != kout) { k = kq[kout]; kout++; } return k; }
u8 robot_wants(void) { u32 b; static u32 f; if (kin != kout || fields - f < 2) return 0; f = fields; b = think(); f = fields; if (!b) return 0; presses++; state(b, long_ ? long_ * 6 / 100 : 3); state(0, 3); long_ = 0; return 1; }
volatile u32 robot_go, robot_v[4]; void robot_start(void) { while (!robot_go) ; robot_seed = robot_v[0]; want_games = robot_v[1]; memset(&opt, 0, sizeof opt); opt.lex = robot_v[2]; opt.watch = robot_v[3]; opt.plies = plies = 2; rx = robot_seed * 2654435761u + 1; opt.light = robot_seed >> 1 & 1; opt.styled = robot_seed & 1; opt.vowels = robot_seed >> 2 & 1; if (robot_seed >= 100) opt.level = opt.level2 = 1 + robot_seed % 4; vid.light = opt.light; }
volatile u32 robot_done; void robot_end(void) { out("robot: %lu games, %lu of its turns, %lu tiles laid (%lu by number keys), %lu exchanges, %lu presses, %lu long, %lu times all taken back, %u texts cut, %lu BAD\n", games, turns, laid, chorded, exch, presses, longs, cleared, cut, bads); robot_done = 1; for (;;) ; }
u8 robot_stays(void) { return 0; } void robot_sim(u8 a, u8 n) { } void robot_turn(void) { }
