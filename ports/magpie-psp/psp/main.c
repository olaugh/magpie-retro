/* MAGPIE for the PSP: starts and ends the program, finds room for the review, reads the words, and what the console wants: HOME, sleep. The game itself is in ../shared */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <pspkernel.h>
#include <psppower.h>
#include <psputility.h>
#include "app.h"
#include "sim.h"
#include "heat.h"
#include "input.h"
#include "../screen/vid.h"
#include "data.h"
#include "wmp.h"
#include "pad.h"
PSP_MODULE_INFO("MAGPIE", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);
PSP_MAIN_THREAD_STACK_SIZE_KB(256);
#ifndef HEAPKB
#define HEAPKB -1024                            /* all there is but 1 MB, for the threads' stacks. The tests give 20480, less than a PSP-1000 has */
#endif
PSP_HEAP_SIZE_KB(HEAPKB);
u32 heap_left(void) { return 0; }
static Best bests[MAXTURNS]; Best *best_of(u8 n) { return bests + n; } void best_keep(u8 n) { (void)n; }
static Kept kepts[(MAXTURNS + 1) / 2]; void v_kept(Kept *k, u8 i, u8 save) { if (save) kepts[i] = *k; else *k = kepts[i]; }
/* the heat maps, 77 KB for each of the person's turns that is simulated and one for MAGPIE's: 2 MB if a game had the most turns. Taken when first wanted */
Heat *heat_room(u8 n) { static Heat *room[(MAXTURNS + 1) / 2 + 1]; u8 i = whose(n) == you ? n >> 1 : (MAXTURNS + 1) / 2; if (!room[i]) room[i] = (Heat *)calloc(1, sizeof(Heat)); return room[i]; }
const char *const lexlist[] = {"NWL23", "CSW24"}; const u8 nlex = 2; u8 data_stop;
/* time asleep does not count: the callback notes when sleep began, and how long it was is taken off once the console is awake. Works whether the system's own count stood still meanwhile or not */
static volatile u32 slept_at, asleep; static volatile u8 sleeping, woke; static u32 clock_mhz = 333;
u16 v_ticks(void) { static u32 last; static unsigned long long t; u32 n; if (asleep) { last += asleep; asleep = 0; } n = now_us(); if ((s32)(n - last) > 0) { t += (u32)(n - last); last = n; } return (u16)(t * 3 / 50000); }
static int on_power(int a, int info, void *p) { (void)a; (void)p; if (info & (PSP_POWER_CB_SUSPENDING | PSP_POWER_CB_STANDBY)) { if (!sleeping) { sleeping = 1; slept_at = now_us(); } } else if (info & PSP_POWER_CB_RESUME_COMPLETE) { if (sleeping) { asleep += now_us() - slept_at; sleeping = 0; } woke = 1; } return 0; }
static int on_exit_(int a, int b, void *p) { (void)a; (void)b; (void)p; leave = 2; return 0; }
static int callbacks(SceSize n, void *p) { int c = sceKernelCreateCallback("exit", on_exit_, 0); (void)n; (void)p; sceKernelRegisterExitCallback(c); c = sceKernelCreateCallback("power", on_power, 0); scePowerRegisterCallback(0, c); sceKernelSleepThreadCB(); return 0; }
static void fast(void) { scePowerSetClockFrequency(clock_mhz, clock_mhz, clock_mhz / 2); }
/* while nothing is to be done the processor waits for the next look; awake again, it wants its speed set again */
void working(void) { if (woke) { woke = 0; fast(); show_all(); } sceKernelDelayThread(4000); }
u16 newseed(void) { static u16 k;
#ifdef ROBOT
  extern u32 robot_seed; return (u16)(robot_seed + 7919u * k++);
#endif
  { u32 t = now_us() ^ sceKernelLibcTime(0); return (u16)(t ^ t >> 16) | 1; } }
u8 lex_there(u8 i) { return data_there(lexlist[i], "GDG"); }
static void progress(u32 done, u32 all) { static u32 t0; u32 t = now_ms(); if (t - t0 < 100 && done < all) return; t0 = t; read_at = (u16)(done >> 10); read_of = (u16)(all >> 10); show(); }
u8 load_words(u8 lex) { data_stop = 0; if (!data_load(lexlist[lex], 0, progress)) return 0; lexname = lexlist[lex]; notice = 0; return 1; }
int main(int c, char **v) { int t; (void)c; now_init(); files_dir(v[0]); data_dir = dir; { FILE *f; char p[90]; sprintf(p, "%sCLOCK.TXT", dir); if ((f = fopen(p, "r")) != 0) { int m; if (fscanf(f, "%d", &m) == 1 && m >= 100 && m <= 333) clock_mhz = m; fclose(f); } }       /* a file with 222 in it saves the battery */
  fast(); t = sceKernelCreateThread("callbacks", callbacks, 0x11, 0x1000, PSP_THREAD_ATTR_USER, 0); if (t >= 0) sceKernelStartThread(t, 0, 0);
  opt_load(); vid_detect(); vid.light = opt.light; if (!lex_there(opt.lex) && lex_there(1 - opt.lex)) opt.lex = 1 - opt.lex; in_start(0); mode_try(0);
#ifdef TESTING
  { struct mallinfo m = mallinfo(); void *volatile a = 0; u32 n = 60u << 20; for (; n && !(a = malloc(n)); n -= 65536) ; free(a); printf("heap: %u KB free in one piece\n", (unsigned)(n >> 10)); (void)m; }
#endif
#ifdef ROBOT
  { extern void robot_start(void), robot_end(void); robot_start(); app(); robot_end(); }
#else
  app();
#endif
  in_end(); sceKernelExitGame(); return 0; }
