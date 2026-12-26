/* The words on the Nintendo 64: which parts of the files lie in memory and which stay on the cartridge. With 8 MB everything is in memory. With 4 MB: the leaves, the part of the word graph that games
   read most (host/mkng.c has put it in front), and as many pieces of the rest as there is room for; the rated players' words are read from the cartridge one by one. See DESIGN.md */
#include <string.h>
#include "hw.h"
#include "data.h"
#include "platform.h"
u8 *lexmem, *lvsmem, *wkmem; u8 lexcsw; const char *data_dir = ""; char map_note[64]; extern u8 data_stop;
static u32 got, all, graph_, wk_; static void (*tell)(u32, u32);
static const RomFile *the(const char *lx, const char *ext) { char b[20]; strcpy(b, lx); strcat(b, "."); strcat(b, ext); return rom_file(b); }
static void take(void *to, const RomFile *f, u32 size) { u32 a = 0; while (a < size) { u32 n = size - a > 0x10000 ? 0x10000 : size - a; pi_read((u8 *)to + a, f->at + a, (n + 15) & ~15u); a += n; got += n; if (tell) tell(got, all); } }
u8 data_there(const char *lx, const char *ext) { return the(lx, ext) != 0; }
u32 free_ram(void) { return room_left(); }
void now_init(void) { }
#ifndef OLDGRAPH
void ng_fetch(u16 *to, u32 a) { pi_begin(to, graph_ + a * 2, NG_PAGE * 2); pi_wait(); }
#endif
u8 wk_at(u32 i) { if (wkmem) return wkmem[i]; pi_wait(); { u32 a = wk_ + i; return REG(0xB0000000 | (a & ~3u)) >> (24 - 8 * (a & 3)); } }
#ifndef KEEPFREE
#define KEEPFREE 0              /* bytes that the game wants for the review's heat maps */
#endif
u8 data_load(const char *lx, u8 map, void (*progress)(u32, u32)) { static u32 mark; const RomFile *b = the(lx, "LVS"), *c = the(lx, "WK"), *a = the(lx, "NG"); (void)map; if (!a || !b || !c) return 0; if (!mark) mark = room_mark(); else room_back(mark); tell = progress; got = 0;
  lexcsw = lx[0] == 'C'; lvsmem = room(b->size + 16); wkmem = 0; wk_ = c->at; graph_ = a->at; if (!lvsmem) return 0;
  { static u16 h[8] ALIGN16; u32 hot, left; pi_read(h, a->at, 16); hot = (u32)h[4] << 16 | h[5]; ng_root = (u32)h[2] << 16 | h[3]; ng_loads = 0; left = room_left();
    if (left > a->size + KEEPFREE + 4096) { ng_hot = a->size / 2; if (left > a->size + c->size + KEEPFREE + 4096) wkmem = room(c->size + 16); lexmem = room(a->size + 16); } else { u32 t = (a->size / 512 / (NG_PAGE / 256.0f)) * 2 + 64; if (left < hot * 2 + t + KEEPFREE + 16384) { out("no room for the words: %lu", left); return 0; } ng_hot = hot; lexmem = room(hot * 2 + 16); ng_where = room(t); memset(ng_where, 0, t); left = room_left() - KEEPFREE; ng_frames = (u16)((left - 8192) / (NG_PAGE * 2 + 2) > 2000 ? 2000 : (left - 8192) / (NG_PAGE * 2 + 2)); ng_page = room(ng_frames * 2); memset(ng_page, 0, ng_frames * 2); ng_frame = room((ng_frames + 1) * NG_PAGE * 2); if (!ng_frame) return 0; ng_frame = (u16 *)(((u32)ng_frame + NG_PAGE * 2 - 1) & ~(u32)(NG_PAGE * 2 - 1)); }
    ng_base = (u16 *)lexmem; ng_hotbytes = ng_hot * 2; all = b->size + (wkmem ? c->size : 0) + ng_hot * 2; take(lvsmem, b, b->size); if (wkmem) take(wkmem, c, c->size); take(lexmem, a, ng_hot * 2); out("words: %lu KB of %lu in memory, %d pieces, %lu KB left", ng_hot >> 9, a->size >> 10, ng_hot * 2 < a->size ? ng_frames : 0, room_left() >> 10); }
  return 1; }
