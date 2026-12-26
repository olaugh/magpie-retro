/* MAGPIE for the PlayStation: starts the program, finds room for the review, reads the words. The game itself is in ../shared */
#include <string.h>
#include "hw.h"
#include "app.h"
#include "sim.h"
#include "heat.h"
#include "input.h"
#include "../screen/vid.h"
#include "data.h"
#include "platform.h"
#include "pad.h"
#include "t3.h"
#include "card.h"
static Best bests[MAXTURNS]; Best *best_of(u8 n) { return bests + n; } void best_keep(u8 n) { (void)n; }
static Kept kepts[2][(MAXTURNS + 1) / 2]; void v_kept(Kept *k, u8 i, u8 save) { Kept *o = &kepts[you][i]; if (save) *o = *k; else *k = *o; }
/* the heat maps, 39 KB for each turn that is simulated: as many as there is room for after the words. When all are taken the one that was wanted longest ago goes */
static Heat *maps[16]; static u32 used_[16], uses; static u8 nmaps; void wk_drop(void); void heat_forget(void) { nmaps = 0; }
Heat *heat_room(u8 n) { u8 i, k = 0; if (!nmaps) { wk_drop(); while (nmaps < 16 && room_left() > sizeof(Heat) + 64) { used_[nmaps] = 0; maps[nmaps++] = room(sizeof(Heat)); } } for (i = 0; i < nmaps; i++) { if (used_[i] && maps[i]->turn == n && maps[i]->arms) { used_[i] = ++uses; return maps[i]; } if (used_[i] < used_[k]) k = i; } if (!nmaps || heat_only) return 0; memset(maps[k], 0, sizeof(Heat)); maps[k]->turn = n; used_[k] = ++uses; return maps[k]; }
const char *const lexlist[] = {"NWL23", "CSW24"}; const u8 nlex = 2; u8 data_stop; extern u32 *presets; extern void *prerest;
u16 v_ticks(void) { return (u16)(count64() / 70560); }
/* called often while the engine thinks: what moves on the screen goes on */
void meanwhile(void) { static u32 f; if (f == fields || !vid.l) return; f = fields; t3_tick(); }
/* called while there is nothing to do: until the next picture */
void working(void) { u32 f = fields; meanwhile(); while (f == fields) ; meanwhile(); }
u16 newseed(void) { static u16 k;
#ifdef ROBOT
  extern u32 robot_seed; return (u16)(robot_seed + 7919u * k++);
#endif
  { u32 t = (u32)count64(); return (u16)(t ^ t >> 16) | 1; } }       /* when the person pressed the button, in quarters of a millionth of a second */
u8 lex_there(u8 i) { return data_there(lexlist[i], "GR"); }
static void progress(u32 done, u32 all) { static u32 t0; u32 t = now_ms(); if (t - t0 < 60 && done < all) return; t0 = t; read_at = (u16)(done >> 10); read_of = (u16)(all >> 10); show(); }
u8 load_words(u8 lex) { data_stop = 0; nmaps = 0; if (!data_load(lexlist[lex], 0, progress)) return 0; lexname = lexlist[lex]; notice = store_text(); return 1; }
void main_(void) { now_init(); if (!cd_start()) out("no disc"); vid_detect(); t3_init(); prerest = room(PRES * 16); presets = low_room(PRES * 4); if (!presets) presets = room(PRES * 4);
  opt_load(); vid.light = opt.light; out("room for the words: %lu KB", room_left() >> 10); in_start(0); mode_try(0);
#ifdef ROBOT
  { extern void robot_start(void), robot_end(void); robot_start(); app(); robot_end(); }
#endif
  for (;;) { leave = 0; app(); } }
