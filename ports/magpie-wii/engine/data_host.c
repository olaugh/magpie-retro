/* The word files on the Mac, for the tests. DATA: their directory, with a / at its end */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "engine.h"
#include "data.h"
#include "platform.h"
u8 *lexmem, *lvsmem, *wkmem; u32 root_; u8 lexcsw; const char *data_dir = ""; char map_note[64]; extern u32 *presets; extern void *prerest;
void now_init(void) { } u32 free_ram(void) { return 0xFFFFFFFFu; }
u32 now_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (u32)(t.tv_sec * 1000000ull + t.tv_nsec / 1000); } /* CLOCK_SCALE="N M": the program's own processor time, N times, and M times while clock_kind is set: a slower machine's clock (tools/hostmatch.sh) */
u8 clock_kind; u32 now_ms(void) { static double k[2] = {-1, 0}, sum, last; struct timespec t; if (k[0] < 0) { k[0] = 0; if (getenv("CLOCK_SCALE")) { sscanf(getenv("CLOCK_SCALE"), "%lf %lf", &k[0], &k[1]); if (!k[1]) k[1] = k[0]; } } if (k[0] > 0) { double c; clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t); c = t.tv_sec * 1e3 + t.tv_nsec / 1e6; sum += (c - last) * k[clock_kind]; last = c; return (u32)(unsigned long long)sum; } clock_gettime(CLOCK_MONOTONIC, &t); return (u32)(t.tv_sec * 1000ull + t.tv_nsec / 1000000); }
static u8 *whole(const char *lx, const char *ext) { char b[300]; FILE *f; u8 *p; long n; sprintf(b, "%s%s.%s", data_dir, lx, ext); f = fopen(b, "rb"); if (!f) return 0; fseek(f, 0, SEEK_END); n = ftell(f); rewind(f); p = malloc(n + 16); fread(p, 1, n, f); fclose(f); return p; }
u8 data_there(const char *lx, const char *ext) { u8 *p = whole(lx, ext); if (p) free(p); return p != 0; }
u8 data_load(const char *lx, u8 map, void (*tell)(u32, u32)) { (void)map; (void)tell; lexmem = whole(lx, "GR"); lvsmem = whole(lx, "LV"); wkmem = whole(lx, "WK"); if (!lexmem || !lvsmem || !wkmem) return 0; root_ = ((u32 *)lexmem)[1] * 4; lexcsw = lx[0] == 'C' && !getenv("NWLPEG"); if (!presets) { presets = malloc(PRES * 4); prerest = malloc(PRES * 16); } return 1; }
