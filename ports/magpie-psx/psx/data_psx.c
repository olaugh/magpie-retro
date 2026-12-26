/* The words on the PlayStation: the graph and the leaves of one list lie in memory; how well known the words are, for the rated players, only when one is chosen (wk_want). See DESIGN.md, Memory */
#include <string.h>
#include "hw.h"
#include "data.h"
#include "platform.h"
#include "wk.h"
u8 *lexmem, *lvsmem, *wkmem; u32 root_; u8 lexcsw; const char *data_dir = ""; char map_note[64]; extern u8 data_stop; u8 wk_want; extern u32 *presets; extern void *prerest; extern u32 pre_room(void);
static const RomFile *the(const char *lx, const char *ext) { char b[20]; strcpy(b, lx); strcat(b, "."); strcat(b, ext); return rom_file(b); }
u8 data_there(const char *lx, const char *ext) { return the(lx, ext) != 0; } u32 free_ram(void) { return room_left(); } void now_init(void) { }
static const RomFile *wk_file; static u32 tail_; void heat_forget(void);
static u32 got, all; static u8 take(void *to, const RomFile *f, void (*tell)(u32, u32)) { u8 k; cd_begin(to, f->at, f->size); while (!(k = cd_wait())) if (tell) tell(got + cd_got, all); got += f->size; return k == 1; }
u8 data_load(const char *lx, u8 map, void (*tell)(u32, u32)) { static u32 mark; const RomFile *a = the(lx, "GR"), *b = the(lx, "LV"), *c = the(lx, "WK"); (void)map; if (!a || !b || !c) return 0; if (!mark) mark = room_mark(); else room_back(mark); got = 0; wkmem = 0; lexcsw = lx[0] == 'C';
  lexmem = room(a->size); lvsmem = room(b->size); if (!lexmem || !lvsmem) return 0; if (wk_want) wkmem = room(c->size); all = a->size + b->size + (wkmem ? c->size : 0);
  if (!take(lexmem, a, tell) || !take(lvsmem, b, tell) || (wkmem && !take(wkmem, c, tell))) return 0; cd_stop(); wk_file = c; tail_ = room_mark(); if (tell) tell(all, all); root_ = (u32)lexmem + ((u32 *)lexmem)[1] * 4; out("words: %s, %lu KB, %lu KB left, %lu sectors read again", lx, all >> 10, room_left() >> 10, cd_again); return 1; }
/* what is left after the list is for the heat maps of the review or for these: with CSW24 there is not room for both */
u8 wk_get(void) { if (!wk_file) return 0; heat_forget(); room_back(tail_); wkmem = room(wk_file->size); if (!wkmem) return 0; if (!take(wkmem, wk_file, 0)) wkmem = 0; cd_stop(); return wkmem != 0; }
void wk_drop(void) { if (wkmem && tail_) { wkmem = 0; room_back(tail_); } }
