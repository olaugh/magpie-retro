/* MAGPIE for the Wii: starts the program, finds room for the review, reads the words. The game itself is in ../shared */
#include <string.h>
#include "hw.h"
#include "ios.h"
#include "bt.h"
#include "app.h"
#include "sim.h"
#include "heat.h"
#include "input.h"
#include "../screen/vid.h"
#include "data.h"
#include "platform.h"
#include "pad.h"
#include "t3.h"
#include "store.h"
#include "brain.h"
static Best bests[MAXTURNS]; Best *best_of(u8 n) { return bests + n; } void best_keep(u8 n) { (void)n; }
static Kept kepts[2][(MAXTURNS + 1) / 2]; void v_kept(Kept *k, u8 i, u8 save) { Kept *o = &kepts[you][i]; if (save) *o = *k; else *k = *o; }
/* the heat maps, 77 KB for each turn that is simulated: one for every turn there can be */
#define NMAPS MAXTURNS
static Heat *maps[NMAPS]; static u32 used_[NMAPS], uses;
Heat *heat_room(u8 n) { u8 i, k = 0; for (i = 0; i < NMAPS; i++) { if (used_[i] && maps[i]->turn == n && maps[i]->arms) { used_[i] = ++uses; return maps[i]; } if (used_[i] < used_[k]) k = i; } memset(maps[k], 0, sizeof(Heat)); maps[k]->turn = n; used_[k] = ++uses; return maps[k]; }
const char *const lexlist[] = {"NWL23", "CSW24"}; const u8 nlex = 2; u8 data_stop; extern u32 *presets; extern void *prerest;
u16 v_ticks(void) { return (u16)(count64() / 1012500); }
/* called often while the engine thinks: what moves on the screen goes on, and the pointer */
void meanwhile(void) { static u32 f; if (f == fields || !vid.l) return; f = fields; in_tick(); t3_tick(); }
/* called while there is nothing to do: until the next picture */
void working(void) { u32 f = fields; meanwhile(); while (f == fields) ; meanwhile(); }
u16 newseed(void) { static u16 k;
#ifdef ROBOT
  extern u32 robot_seed; return (u16)(robot_seed + 7919u * k++);
#endif
  { u32 t = (u32)count64(); return (u16)(t ^ t >> 16) | 1; } }       /* when the person pressed the button, in sixtieths of a millionth of a second */
u8 lex_there(u8 i) { return data_there(lexlist[i], "GR"); }
static void progress(u32 done, u32 all) { static u32 t0; u32 t = now_ms(); if (t - t0 < 60 && done < all) return; t0 = t; read_at = (u16)(done >> 10); read_of = (u16)(all >> 10); show(); }
u8 load_words(u8 lex) { data_stop = 0; if (!data_load(lexlist[lex], 0, progress)) return 0; lexname = lexlist[lex]; notice = store_text(); return 1; }
#define TT (4 << 20)             /* the endgame's table and its lists of plays: DESIGN.md, Endgame */
void main_(void) { u8 i; now_init(); vid_detect(); opt_load(); t3_init(); for (i = 0; i < NMAPS; i++) maps[i] = room2(sizeof(Heat)); { void *a = room(TT), *b = room(TT); brain_memory(a, TT, b, TT); }
  presets = room(PRES * 4); prerest = room(PRES * 16); vid.light = opt.light; out("room left: %lu KB, %lu KB", room_left() >> 10, room2_left() >> 10); in_start(0); bt_start(); mode_try(0);
#ifdef ROBOT
  { extern void robot_start(void), robot_end(void); robot_start(); app(); robot_end(); }
#endif
  leave = 0; app(); bt_stop(); sys_leave(0); }
