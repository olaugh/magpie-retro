/* A person for the tests (make $(WORK)/robot/EBOOT.PBP): it sees what the panel shows and answers with the buttons only, as in_psp.c would read them from the console. It plays its games with the engine's best play,
   by both ways of laying tiles, with tiles taken back, exchanges, looks at the pages, and goes through the review; and it checks that what was played is what it meant.
   ROBOT.TXT beside the program: SEED GAMES. Prints a line for each game, BAD lines for what is wrong, and at the end the texts that did not fit */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pspkernel.h>
#include <pspctrl.h>
#include "app.h"
#include "sim.h"
#include "../screen/vid.h"
#include "input.h"
#include "pad.h"
u32 robot_seed = 1; static u32 rx = 1, bads, games, want_games = 1, presses, turns, laid, exch, chorded, backs; extern u8 myturn, choosing;
static u32 R(u32 n) { rx ^= rx << 13; rx ^= rx >> 17; rx ^= rx << 5; return rx % n; }
#define BAD(...) { bads++; printf("BAD game %u turn %d: ", (unsigned)games, G.n); printf(__VA_ARGS__); printf("\n"); }
#define X PSP_CTRL_CROSS
#define O PSP_CTRL_CIRCLE
#define T PSP_CTRL_TRIANGLE
#define RT PSP_CTRL_RTRIGGER
static u8 going; static Play plan; static u8 have = 255, way, moved, mark, idle_, seen, steps_, shown_; static u16 stuck; static u32 t_rev;
static const u32 chb[7] = {PSP_CTRL_LEFT, PSP_CTRL_UP, PSP_CTRL_DOWN, PSP_CTRL_RIGHT, PSP_CTRL_SQUARE, PSP_CTRL_TRIANGLE, PSP_CTRL_CIRCLE};
static u8 find(u8 t, u8 marked) { u8 i; for (i = 0; i < 7; i++) if (slot[i] == t && !used[i] && !(marked && (rmark >> i & 1))) return i; return 255; }
static u32 to_item(u8 want) { return msel == want ? X : msel < want ? PSP_CTRL_DOWN : PSP_CTRL_UP; }
static u32 letter_at; static u8 lt;
static u8 want_np = 255; static u16 long_; static u32 longs, cleared;     /* tiles that must lie there at the next look; the next press is held so many ms */
static u32 think(void) { u8 i, k, s, t; u8 sq;
  if (stuck++ > 4000) { BAD("stuck: side %d np %d held %d cur %02x", side, np, held, cur) stuck = 0; leave = 2; return 0; }
  if (side == P_TITLE) return to_item(mitem[0][0] == 'G' && !going ? 1 : 0);
  if (side == P_LETTERS) { k = lt; if (letterpick == k) return X; return letterpick / 6 != k / 6 && letterpick % 6 == k % 6 ? PSP_CTRL_DOWN : PSP_CTRL_RIGHT; }
  if (side == P_UNSEEN || side == P_KEYS) return O;
  if (side == P_HIST && viewn != 255) { if (R(4)) return PSP_CTRL_LTRIGGER; return O; }
  if (side == P_MENU) { if (mitem[0][0] == 'N') return to_item(1); if (mtitle[0] == 'H') return O; if (mtitle[0] == 'O') { if (!shown_) { shown_ = 1; return PSP_CTRL_UP; } return O; } if (side == P_MENU && phase == 2 && G.over) return to_item(games < want_games ? 2 : 3); if (seen == 2) { if (msel == 3) seen = 3; return to_item(3); } if (have == G.n && plan.dir == EXCHANGE) return to_item(1); if (have == G.n && plan.dir == PASS) return to_item(2); return O; }
  if (side == P_SUM) { have = 255; if (phase == 0) return X; if (phase == 1) return 0; if (seen < 10) { if (msel < sum.nworst && R(2)) return PSP_CTRL_DOWN; seen = 10; steps_ = 0; t_rev = now_ms(); return X; }
    if (seen == 10) { seen = 11; games++; printf("game %u: %d : %d, %d turns, stuck %u\n", (unsigned)games, G.score[you], G.score[1 - you], G.n, stuck); } return PSP_CTRL_START; }
  if (side == P_MOVES) { stuck = 0; if (simming) { if (sim.n < 30) return 0; return R(2) ? X : T; } if (steps_++ > 40) return O; switch (R(6)) { case 0: return X; case 1: return PSP_CTRL_UP; case 2: return PSP_CTRL_DOWN; case 3: return PSP_CTRL_LTRIGGER; case 4: return RT; default: return !G.t[at].bag ? PSP_CTRL_SQUARE : PSP_CTRL_RIGHT; } }
  if (!myturn || side != P_HIST) return 0;
  if (have != G.n) { if (np) { BAD("tiles laid before the turn") } if (have != 255 && G.n >= 2 && have == G.n - 2 && !same_play(&G.t[have].p, &plan)) BAD("another play was made than was meant") if (have != 255 && have == G.n - 2 && G.t[have].p.score != plan.score) BAD("score") stuck = 0; have = G.n; turns++; wanted = 1; generate(); plan = top[0]; if (inbag >= 7 && plan.dir <= DOWN && !R(9)) { for (i = 0; i < 7 && i < 3; i++) plan.t[i] = G.t[G.n].rack[0], plan.t[i] = slot[i]; plan.dir = EXCHANGE; plan.n = plan.len = 3; plan.sq = 0; plan.score = 0; } way = R(3); moved = 0; mark = R(3) == 0; if (seen < 10) seen = R(8); else seen = 0; }
  if (seen == 1) { seen = 4; return PSP_CTRL_SELECT; } if (seen == 2 && G.n > 1) return PSP_CTRL_START; if (seen == 5) { seen = 4; return PSP_CTRL_SQUARE; }
  if (plan.dir == PASS && !choosing) return PSP_CTRL_START;
  if (plan.dir == EXCHANGE) { if (!choosing) return PSP_CTRL_START; { u8 need[27], n = 0; memset(need, 0, 27); for (i = 0; i < plan.n; i++) need[plan.t[i]]++; for (i = 0; i < 7; i++) if (rmark >> i & 1) { need[slot[i]]--; n++; } if (n == plan.n) { exch++; return T; } for (i = 0; i < 7; i++) if (!(rmark >> i & 1) && slot[i] != 255 && need[slot[i]] && need[slot[i]] < 8) break; if (way) return RT | chb[i]; return held == i ? X : PSP_CTRL_RIGHT; } }
  if (chord) return 0;
  if (want_np != 255) { if (np != want_np) BAD("%d tiles lie there, not %d", np, want_np) want_np = 255; }
  /* the first tile not laid yet */
  for (i = 0, sq = plan.sq; i < plan.len; i++, sq += plan.dir ? 16 : 1) { if (!(t = plan.t[i])) continue; for (k = 0; k < np && psq[k] != sq; k++) ; if (k == np) break; }
  if (i == plan.len) { if (mark == 1 && np) { mark = 2; backs++; if (held == 255 && R(2)) { long_ = 800; want_np = 0; cleared++; } return O; } if (pvr != OK || pv.score != plan.score) BAD("the move laid is not what was meant: %d, %d points for %d", pvr, pv.score, plan.score) return T; }
  if (held != 255 && !used[held] && cur == sq) { s = held; k = t & BLANK ? 0 : t; lt = (t & 31) - 1; if (slot[s] == k) { laid++; return X; } return R(5) ? PSP_CTRL_RIGHT : PSP_CTRL_LEFT; }
  if (held != 255) return O;
  if (cur != sq) { u8 a = (cur & 15) != (sq & 15), b = (cur >> 4) != (sq >> 4); if (!R(12)) return PSP_CTRL_UP << R(4); if (a && (!b || R(2))) return (cur & 15) < (sq & 15) ? PSP_CTRL_RIGHT : PSP_CTRL_LEFT; return (cur >> 4) < (sq >> 4) ? PSP_CTRL_DOWN : PSP_CTRL_UP; }
  if (tarrow != plan.dir + 1) return PSP_CTRL_LTRIGGER;
  k = t & BLANK ? 0 : t; lt = (t & 31) - 1; s = find(k, 0); if (s == 255) { BAD("tile %d is not on the rack", k) leave = 2; return 0; }
  if (way) { laid++; chorded++; want_np = np + 1; if (!R(4)) { long_ = 800; longs++; } return RT | chb[s]; } return X; }
/* a press, then all let go; a chord: R first. Some are held for longer than it takes to take all tiles back. With an odd seed cross and circle are changed over */
u32 robot_pad(void) { static u32 q[4], until; static u8 n, a; u32 b; if (until) { if ((s32)(now_ms() - until) < 0) { sceKernelDelayThread(2000); return q[a - 1]; } until = 0; } if (a < n) { b = q[a++]; if (long_ && b && b != RT) { until = now_ms() + long_; long_ = 0; } return b; } opt.spare2[0] = robot_seed & 1; b = think(); if (opt.spare2[0] && (b == X || b == O)) b ^= X | O; if (!b) { sceKernelDelayThread(2000); return 0; } presses++; a = n = 0; if ((b & RT) && b != RT) q[n++] = RT; q[n++] = b; if ((b & RT) && b != RT) q[n++] = RT; q[n++] = 0; b = q[a++]; if (long_ && b != RT) { until = now_ms() + long_; long_ = 0; } return b; }
void robot_start(void) { FILE *f; char p[90]; sprintf(p, "%sROBOT.TXT", dir); if ((f = fopen(p, "r")) != 0) { unsigned s, g; if (fscanf(f, "%u %u", &s, &g) == 2) { robot_seed = s; want_games = g; } fclose(f); } rx = robot_seed * 2654435761u + 1; }
void robot_end(void) { void *volatile a = 0; u32 n = 60u << 20; for (; n && !(a = malloc(n)); n -= 16384) ; printf("heap at the end: %u KB free in one piece\n", (unsigned)(n >> 10)); printf("robot: %u games, %u of its turns, %u tiles laid (%u with R held), %u exchanges, %u presses, %u tiles laid with a long press, %u times all taken back, %u texts cut, %u BAD\n", (unsigned)games, (unsigned)turns, (unsigned)laid, (unsigned)chorded, (unsigned)exch, (unsigned)presses, (unsigned)longs, (unsigned)cleared, (unsigned)cut, (unsigned)bads); }
u8 robot_stays(void) { return 0; }
