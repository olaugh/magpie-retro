/* The words on the GameCube: the graph, the leaves and how well known the words are, all of one list in memory. See DESIGN.md, Memory */
#include <string.h>
#include <stdio.h>
#include "hw.h"
#include "data.h"
#include "platform.h"
u8 *lexmem, *lvsmem, *wkmem; u32 root_; u8 lexcsw; const char *data_dir = ""; char map_note[64]; extern u8 data_stop;
static const RomFile *the(const char *lx, const char *ext) { char b[20]; sprintf(b, "%s.%s", lx, ext); return rom_file(b); }
u8 data_there(const char *lx, const char *ext) { return the(lx, ext) != 0; } u32 free_ram(void) { return room_left(); } void now_init(void) { }
/* the room for the larger list is taken once, so that a change of the list moves nothing */
u8 data_load(const char *lx, u8 map, void (*tell)(u32, u32)) { static u8 *place[3]; static u32 big[3]; static const char *const ext[3] = {"GR", "LV", "WK"}; const RomFile *f[3]; u32 got = 0, all = 0; u8 i, k; (void)map;
  if (!big[0]) for (i = 0; i < 3; i++) { const RomFile *a = the("NWL23", ext[i]), *b = the("CSW24", ext[i]); big[i] = a ? a->size : 0; if (b && b->size > big[i]) big[i] = b->size; place[i] = room(big[i]); if (!place[i]) return 0; }
  for (i = 0; i < 3; i++) { f[i] = the(lx, ext[i]); if (!f[i]) return 0; all += f[i]->size; } lexcsw = lx[0] == 'C';
  for (i = 0; i < 3; i++) { u32 a; for (a = 0; a < f[i]->size; ) { u32 n = f[i]->size - a; if (n > 0x10000) n = 0x10000; cd_begin(place[i] + a, f[i]->at + a, n); while (!(k = cd_wait())) ; if (k != 1 || data_stop) return 0; a += n; got += n; if (tell) tell(got, all); } }
  lexmem = place[0]; lvsmem = place[1]; wkmem = place[2]; root_ = (u32)lexmem + ((u32 *)lexmem)[1] * 4; out("words: %s, %lu KB, %lu KB left", lx, all >> 10, room_left() >> 10); return 1; }
