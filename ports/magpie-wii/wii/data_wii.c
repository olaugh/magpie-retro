/* The words on the Wii: both lists are part of the program, which the loader puts into the first memory, so there is nothing to read and a change of the list takes no time. See DESIGN.md, Memory */
#include <string.h>
#include <stdio.h>
#include "hw.h"
#include "data.h"
#include "platform.h"
#ifndef TESTPOS
#define TESTPOS 32
#endif
u8 *lexmem, *lvsmem, *wkmem; u32 root_; u8 lexcsw; const char *data_dir = ""; char map_note[64]; extern u8 data_stop;
/* the tests' commands: tools/setcfg.py writes over them in a finished program */
char test_cfg[256] ALIGN32 = "MAGPIE-CFG"; char test_pos[TESTPOS] ALIGN32 = "MAGPIE-POS";
#define F(n) extern const u8 n[], n##_end[];
F(NWL23_GR) F(NWL23_LV) F(NWL23_WK) F(CSW24_GR) F(CSW24_LV) F(CSW24_WK)
const RomFile *rom_file(const char *n) { static RomFile f[9]; static u8 done; u8 i; if (!done) { i = 0; done = 1;
#define G(a, b) f[i].name = #a "." #b; f[i].at = (u32)a##_##b; f[i].size = a##_##b##_end - a##_##b; i++;
    G(NWL23, GR) G(NWL23, LV) G(NWL23, WK) G(CSW24, GR) G(CSW24, LV) G(CSW24, WK) f[6].name = "CFG"; f[7].name = "ROBOT"; f[6].at = f[7].at = (u32)test_cfg; f[6].size = f[7].size = sizeof test_cfg; f[8].name = "POS"; f[8].at = (u32)test_pos; f[8].size = strlen(test_pos); }
  for (i = 0; i < 9; i++) if (!strcmp(f[i].name, n)) return &f[i]; return 0; }
u8 cd_start(void) { return 1; } u8 cd_read(void *to, u32 at, u32 n) { memcpy(to, (void *)at, n); return 1; }
static const RomFile *the(const char *lx, const char *ext) { char b[20]; sprintf(b, "%s.%s", lx, ext); return rom_file(b); }
u8 data_there(const char *lx, const char *ext) { return the(lx, ext) != 0; } u32 free_ram(void) { return room_left(); } void now_init(void) { }
u8 data_load(const char *lx, u8 map, void (*tell)(u32, u32)) { const RomFile *g = the(lx, "GR"), *l = the(lx, "LV"), *w = the(lx, "WK"); (void)map; (void)tell; if (!g || !l || !w) return 0; lexcsw = lx[0] == 'C'; lexmem = (u8 *)g->at; lvsmem = (u8 *)l->at; wkmem = (u8 *)w->at; root_ = (u32)lexmem + ((u32 *)lexmem)[1] * 4; out("words: %s, %lu KB", lx, (g->size + l->size + w->size) >> 10); return 1; }
