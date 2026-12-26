/* Loads the lexicon's files, and says what fits. The small tables are read first, so that they lie in the first 64 MB, the part of memory that a 430TX caches; the word
   map comes last, in one block, which CWSDPMI then maps with 4 MB pages. It is only taken if it fits in real memory: paged to disk it would be of no use. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "engine.h"
#include "wmp.h"
#include "data.h"
#ifndef O_BINARY
#define O_BINARY 0
#endif
#include "platform.h"
#ifdef OLDGRAPH
#define GRAPH "LEX"
#else
#define GRAPH "NG"
#endif
#define SWAPGRAPH for (p = lexmem, i = 0; i + 1 < (u32)(a + 1); i += 2) { u8 t = p[i]; p[i] = p[i + 1]; p[i + 1] = t; }
#define MOST 5400000u
u8 *lexmem, *lvsmem, *wkmem; u8 lexcsw; const char *data_dir = ""; char map_note[64];
static u8 *raw, *mapraw; static u32 rawsize, mapsize; static int fd; static u32 got, all; static void (*tell)(u32, u32);
#ifdef __PSP__
static unsigned machine_mb(void) { return 0; }
#endif
#ifdef __DJGPP__
#include <dpmi.h>
#include <go32.h>
#include <sys/farptr.h>
#include <time.h>
u32 free_ram(void) { __dpmi_free_mem_info m; memset(&m, 0xFF, sizeof m); __dpmi_get_free_memory_information(&m); if (m.total_number_of_free_pages != 0xFFFFFFFFu) return m.total_number_of_free_pages * 4096u; return m.largest_available_free_block_in_bytes; }
/* what the machine has, in MB, by the BIOS; 0 if it does not say. A memory manager may give out less: that of MS-DOS 6.22 knows of 64 MB */
static unsigned machine_mb(void) { __dpmi_regs r; memset(&r, 0, sizeof r); r.x.ax = 0xE801; __dpmi_int(0x15, &r); if (r.x.flags & 1) return 0; if (!r.x.ax && !r.x.bx) { r.x.ax = r.x.cx; r.x.bx = r.x.dx; } return r.x.ax || r.x.bx ? 1 + r.x.ax / 1024 + r.x.bx / 16 : 0; }
/* the BIOS's count of ticks, 18.2 a second, back to 0 at midnight. Not uclock(): a reading that comes out a little before the last one makes that add a whole day */
#define TICK_US 54925.4941
static u32 tick_last, tick_base, tick_first; u32 (*tick_read)(void);
static u32 ticks_now(void) { u32 t = tick_read ? tick_read() : _farpeekl(_dos_ds, 0x46C); if (t < tick_last) { if (tick_last - t > 0x100000UL) tick_base += 0x1800B0UL; else t = tick_last; } tick_last = t; return t + tick_base - tick_first; }
void now_init(void) { tick_base = tick_first = tick_last = 0; tick_first = ticks_now(); }
u32 now_us(void) { return (u32)(unsigned long long)(ticks_now() * TICK_US); }
u32 now_ms(void) { return (u32)(ticks_now() * (TICK_US / 1000)); }
#define ALIGNED(p) ((u8 *)(((unsigned)(p) + 31) & ~31u))
#elif defined __PSP__
#include <pspkernel.h>
#include <malloc.h>
#include <stdint.h>
/* what malloc can still give: the heap is taken from the system once, at the start (PSP_HEAP_SIZE_KB in psp/main.c), so the system's own count does not tell */
/* what the heap has not yet given to malloc */
extern u32 heap_left(void);
u32 free_ram(void) { struct mallinfo m = mallinfo(); return (u32)m.fordblks + heap_left(); }
void now_init(void) { }
u32 now_us(void) { return sceKernelGetSystemTimeLow(); }
u32 now_ms(void) { return (u32)(sceKernelGetSystemTimeWide() / 1000); }
#define ALIGNED(p) ((u8 *)(((uintptr_t)(p) + 63) & ~(uintptr_t)63))
#else
#include <time.h>
#include <stdint.h>
u32 free_ram(void) { const char *e = getenv("RAM"); return e ? (u32)atoi(e) << 20 : 0xFFFFFFFFu; }
static unsigned machine_mb(void) { const char *e = getenv("MACHINE"); return e ? atoi(e) : 0; }
void now_init(void) { }
u32 now_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (u32)(t.tv_sec * 1000000ull + t.tv_nsec / 1000); }
u32 now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (u32)(t.tv_sec * 1000ull + t.tv_nsec / 1000000); }
#define ALIGNED(p) ((u8 *)(((uintptr_t)(p) + 31) & ~(uintptr_t)31))
#endif
static void name(char *b, const char *lexicon, const char *ext) { sprintf(b, "%.60s%.8s.%s", data_dir, lexicon, ext); }
static long size_of(const char *lexicon, const char *ext) { char b[80]; long z; name(b, lexicon, ext); fd = open(b, O_RDONLY | O_BINARY); if (fd < 0) return -1; z = lseek(fd, 0, SEEK_END); lseek(fd, 0, SEEK_SET); return z; }
u8 data_there(const char *lexicon, const char *ext) { long z = size_of(lexicon, ext); if (z < 0) return 0; close(fd); return z > 0; }
extern u8 data_stop;            /* set while it reads: the person will not wait for the word map */
static int take(void *to, u32 n) { u8 *p = (u8 *)to; while (n) { if (data_stop) return 0; int k = read(fd, p, n > 0x8000 ? 0x8000 : n); if (k <= 0) return 0; p += k; n -= k; got += k; } return 1; }
static void shown(u32 at) { (void)at; if (tell) tell(got, all); }
static u8 whole(u8 *to, u32 n) { u32 at = 0; while (at < n) { u32 k = n - at > 0x40000 ? 0x40000 : n - at; if (!take(to + at, k)) { close(fd); return 0; } at += k; shown(at); } close(fd); return 1; }
u8 data_load(const char *lexicon, u8 want_map, void (*progress)(u32 done, u32 all)) { long a, b, c, d; u32 i, need; u8 *p; tell = progress; got = 0; data_stop = 0; wmp_on = 0; map_note[0] = 0;
  d = want_map ? size_of(lexicon, "WMP") : -1; if (d >= 0) close(fd); c = size_of(lexicon, "WK"); if (c >= 0) close(fd); b = size_of(lexicon, "LVS"); if (b >= 0) close(fd); a = size_of(lexicon, GRAPH); if (a < 0) return 0; if (b < 0 || c < 0) { close(fd); return 0; }
  all = a + b + c; need = d > 0 ? wmp_need(d) + 32 : 0;
  if (mapraw && need > mapsize) { free(mapraw); mapraw = 0; }
  { u32 z = a + b + c + 64; if (z > rawsize) { if (raw) free(raw); raw = malloc(MOST > z ? MOST : z); if (!raw) { rawsize = 0; close(fd); return 0; } rawsize = MOST > z ? MOST : z; } }        /* room for either lexicon at once: another block behind the word map would lie high */
  if (d < 0) { if (want_map) strcpy(map_note, "no word map file"); } else if (!mapraw && free_ram() < need + 0x80000u) { unsigned mb = (need + 0x80000u + 0xFFFFF) >> 20; sprintf(map_note, "map: %u MB, %s: %u", mb, machine_mb() >= mb + 8 ? "himem" : "free", (unsigned)(free_ram() >> 20)); d = -1; } else all += d;
  lexcsw = lexicon[0] == 'C'; lexmem = ALIGNED(raw); lvsmem = lexmem + ((a + 1) & ~1); wkmem = lvsmem + b;
  if (!whole(lexmem, a)) return 0; if (size_of(lexicon, "LVS") < 0 || !whole(lvsmem, b)) return 0; if (size_of(lexicon, "WK") < 0 || !whole(wkmem, c)) return 0;
  SWAPGRAPH
#ifndef OLDGRAPH
  /* for the tests: NGCOLD=frames keeps only the hot part as memory, as a console with 4 MB does, and the rest as its cartridge */
  { const u16 *h = (u16 *)lexmem; const char *e = getenv("NGCOLD"); ng_base = h; ng_root = (u32)h[2] << 16 | h[3]; ng_hot = e ? (u32)h[4] << 16 | h[5] : 0xFFFFFFFFu; ng_loads = 0; ng_hotbytes = e ? ng_hot * 2 : 0xFFFFFFFFu; if (e) { ng_frames = atoi(e); ng_frame = (u16 *)(((uintptr_t)malloc((ng_frames + 1) * NG_PAGE * 2) + NG_PAGE * 2 - 1) & ~(uintptr_t)(NG_PAGE * 2 - 1)); ng_where = calloc(65536, 2); ng_page = calloc(ng_frames, 2); } }
#endif
  for (p = lvsmem, i = 0; i + 1 < (u32)b + 1; i += 2) { u8 t = p[i]; p[i] = p[i + 1]; p[i + 1] = t; }
  if (d > 0) { const char *e; if (!mapraw) { mapraw = malloc(need); mapsize = mapraw ? need : 0; } if (!mapraw) { sprintf(map_note, "no room for word map"); return 1; }
    size_of(lexicon, "WMP"); e = wmp_load(ALIGNED(mapraw), wmp_need(d), take, shown); close(fd); if (e) { sprintf(map_note, "%.60s", data_stop ? "word map skipped" : e); data_stop = 0; free(mapraw); mapraw = 0; mapsize = 0; } }
  return 1; }

#ifndef OLDGRAPH
void ng_fetch(u16 *to, u32 a) { memcpy(to, (u16 *)lexmem + a, NG_PAGE * 2); }
#endif
