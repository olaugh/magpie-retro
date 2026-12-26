/* MAGPIE for the Neo Geo: starts the program and shares out the 62 KB. What lies behind the program's own variables is the search's work space; during a review it gives 13 KB of that to the plays found, the simulations' sums and
   the samples of the heat map (tools/time.sh: what the search loses by it). The game itself is in ../shared */
#include <string.h>
#include "app.h"
#include "sim.h"
#include "heat.h"
#include "input.h"
#include "../screen/vid.h"
#include "neo.h"
#include "words.h"
#define TURNS (MAXTURNS / 2)
/* the best plays of a turn, without what the board tells: 152 bytes for ten of them, not 242 */
typedef struct { s16 eq[NBEST], score[NBEST]; u16 mask[NBEST]; u8 sq[NBEST], how[NBEST], t[NBEST][7], n, arms; } Small;       /* mask: a bit for each place that has a tile; how: direction, and the length in the upper half */
typedef struct { Small bests[TURNS + 1]; Kept kepts[TURNS]; u8 log[HEATLOG]; } Review;
extern u32 _bss_end[];
#define TOP 0x10F300UL
#define STACK 2048              /* tools/ng's sp: how deep it goes */
#define REV ((Review *)_bss_end)
static u8 reviewing;
u8 *const heatlog = (u8 *)_bss_end + sizeof(Small) * (TURNS + 1) + sizeof(Kept) * TURNS;
/* ---- the review's plays: unpacked into one place, which review.c and ui.c fill and best_keep() packs again. The person's turns, and one other (FEWBEST) ---- */
static Best best_; static u8 other = 255; static u8 slot_(u8 n) { return whose(n) == you ? n >> 1 : n == other ? TURNS : 255; }
Best *best_of(u8 n) { u8 i, k = slot_(n), m, j; u16 v; const Small *q; Play *p = best_.p; best_.n = 0; if (k == 255) return &best_; q = &REV->bests[k]; best_.n = q->n;
  for (i = 0; i < q->n; i++, p++) { p->eq = q->eq[i]; p->score = q->score[i]; p->sq = q->sq[i]; p->dir = q->how[i] & 15; p->len = q->how[i] >> 4; v = q->mask[i]; for (m = j = 0; m < 16; m++, v >>= 1) p->t[m] = v & 1 ? q->t[i][j++] : 0; p->n = j; } return &best_; }
/* a play as the engine makes it has nothing in t beyond its length; an exchange has its tiles there, of which one may be a blank, 0 */
void best_keep(u8 n) { u8 i, k = slot_(n), m, j; u16 v; Small *q; const Play *p = best_.p; if (k == 255) return; q = &REV->bests[k]; q->n = best_.n; q->arms = best_.n + 1;
  for (i = 0; i < best_.n; i++, p++) { q->eq[i] = p->eq; q->score[i] = p->score; q->sq[i] = p->sq; q->how[i] = p->dir | p->len << 4; for (v = m = j = 0; m < 16 && j < 7; m++) if (p->dir == EXCHANGE ? m < p->n : p->dir != PASS && m < p->len && p->t[m]) { v |= 1 << m; q->t[i][j++] = p->t[m]; } q->mask[i] = v; if (same_play(p, &G.t[n].p)) q->arms = best_.n; } }
u8 best_arms(u8 n) { u8 k = slot_(n); return k == 255 ? 1 : REV->bests[k].arms; }        /* how many plays its simulation has: the best, and the one made if it is not among them */
void best_claim(u8 n) { if (whose(n) == you || n == other) return; if (other < G.n && whose(other) != you) G.t[other].rank = 0; other = n; }
void v_kept(Kept *k, u8 i, u8 save) { if (!reviewing) return; if (save) REV->kepts[i] = *k; else *k = REV->kepts[i]; }
/* ---- who has the room ---- */
static u8 *even(u32 a) { return (u8 *)((a + 3) & ~3UL); }
void room_play(void) { reviewing = 0; words_room(_bss_end, TOP - STACK - (u32)_bss_end); }
void room_review(void) { u8 *w = even((u32)(REV + 1)); if (reviewing) return; reviewing = 1; other = 255; heat_drop(); memset(REV, 0, sizeof(Review)); words_room(w, TOP - STACK - (u32)w); }
/* ---- what shared/ui.c wants to know ---- */
const char *const lexlist[] = {"NWL23", "CSW24"}; const u8 nlex = 2;
/* called often while the engine thinks: the clock goes on */
void meanwhile(void) { static s16 l; if (!G.timed || !vid.l || G.over || l == G.left[G.turn]) return; l = G.left[G.turn]; clock_show(); }
/* called while there is nothing to do: until the next picture */
void working(void) { u32 f = frames; while (f == frames) ; }
/* when the person pressed the button, by the line that the picture is at too */
u16 newseed(void) { u32 t = frames * 264 + (*(volatile u16 *)0x3C0006 >> 7); return (u16)(t ^ t >> 16) | 1; }
u8 lex_there(u8 i) { return 1; }
u8 load_words(u8 lex) { words_open(lex); lexname = lexlist[lex]; notice = 0; return 1; }
int main(void) { screen_start(); vid_detect(); hz = 60; /* of v_ticks, whatever the pictures are */ opt_load(); vid.light = opt.light; in_start(0); mode_try(opt.mode); room_play(); for (;;) { leave = 0; app(); } }
