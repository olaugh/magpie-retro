/* MAGPIE for the Atari Jaguar: starts the program, finds room for the review, opens the words. The game itself is in ../shared */
#include <string.h>
#include <stdarg.h>
#include "hw.h"
#include "app.h"
#include "sim.h"
#include "heat.h"
#include "input.h"
#include "../screen/vid.h"
#include "words.h"
#include "pad.h"
extern void vid_flush(void);
static Best bests[MAXTURNS]; Best *best_of(u8 n) { return bests + n; } void best_keep(u8 n) { (void)n; }
static Kept kepts[2][(MAXTURNS + 1) / 2]; void v_kept(Kept *k, u8 i, u8 save) { Kept *o = &kepts[you][i]; if (save) *o = *k; else *k = *o; }
/* the heat maps: as many as there is room for. When all are taken the one that was wanted longest ago goes */
#define HEATROOM (RAMTOP - LATER)
#define NMAPS (HEATROOM / sizeof(Heat) < 30 ? HEATROOM / sizeof(Heat) : 30)
static u32 used_[30], uses; void heat_forget(void) { memset(used_, 0, sizeof used_); }
#define MAP(i) ((Heat *)LATER + (i))
Heat *heat_room(u8 n) { u8 i, k = 0, nm = NMAPS; for (i = 0; i < nm; i++) { if (used_[i] && MAP(i)->turn == n && MAP(i)->arms) { used_[i] = ++uses; return MAP(i); } if (used_[i] < used_[k]) k = i; } if (heat_only) return 0; memset(MAP(k), 0, sizeof(Heat)); MAP(k)->turn = n; used_[k] = ++uses; return MAP(k); }
const char *const lexlist[] = {"NWL23", "CSW24"}; const u8 nlex = 2;
u16 v_ticks(void) { return (u16)fields; }
/* called often while the engine thinks: the clock goes on */
void meanwhile(void) { static s16 l; if (!G.timed || !vid.l || G.over || l == G.left[G.turn]) return; l = G.left[G.turn]; clock_show(); }
/* called while there is nothing to do: until the next picture */
void working(void) { u32 f = fields; while (f == fields) ; }
u16 newseed(void) { static u16 k;
#ifdef ROBOT
  extern u32 robot_seed; return (u16)(robot_seed + 7919u * k++);
#endif
  { u32 t = halves(); return (u16)(t ^ t >> 16) | 1; } }       /* when the person pressed the button, in half lines */
u8 lex_there(u8 i) { return 1; }
u8 load_words(u8 lex) { heat_forget(); words_open(lex); lexname = lexlist[lex]; notice = 0; return 1; }
int main(void) { jag_start(); vid_detect(); opt_load(); vid.light = opt.light; in_start(0); mode_try(0);
#ifdef ROBOT
  { extern void robot_start(void), robot_end(void); robot_start(); app(); robot_end(); }
#endif
  for (;;) { leave = 0; app(); } }
