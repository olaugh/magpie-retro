/* The Wii without an SDK: what sys.c gives to the rest. Hardware facts from Dolphin's sources (GPL-2.0-or-later) and libogc2 (zlib licence); nothing of Nintendo's */
#ifndef WII_HW_H
#define WII_HW_H
#include <stddef.h>
#include "engine.h"
typedef unsigned long long u64; typedef long long s64; typedef float f32;
#define R32(a) (*(volatile u32 *)(0xCC000000 | (a)))
#define R16(a) (*(volatile u16 *)(0xCC000000 | (a)))
#define W32(a) (*(volatile u32 *)(0xCD000000 | (a)))      /* the chips behind the bridge: serial, and the mailbox to the other processor */
#define PHYS(p) ((u32)(p) & 0x3FFFFFFF)
#define UNCACHED(p) ((void *)((u32)(p) | 0x40000000))
#define ALIGN32 __attribute__((aligned(32)))
/* memory: from the end of the program up, never given back but to a mark. Pieces begin on 32 bytes */
void *room(u32 n); u32 room_left(void); u32 room_mark(void); void room_back(u32 mark);     /* the first memory, 24 MB */
void *room2(u32 n); u32 room2_left(void);               /* the second, 64 MB, of which the system software has the end */
/* time: the processor's own counter, a quarter of the bus's 243 MHz */
#define CLOCK_HZ 60750000u
u64 count64(void); u32 now_us(void), now_ms(void);
static inline u32 count_(void) { u32 t; __asm__ volatile("mftb %0" : "=r"(t)); return t; }
extern volatile u32 fields;                             /* half pictures sent since the start */
extern void (*volatile at_field)(void), (*volatile at_tick)(void);     /* called once a field by its interrupt: the picture's change; the remotes */
u32 irq_off(void); void irq_back(u32 was);
/* caches: a chip that reads memory wants what the processor has written there; what a chip has written the processor must forget */
void cache_out(const void *p, u32 n), cache_drop(void *p, u32 n), cache_flush(const void *p, u32 n);     /* written; forgotten; written and forgotten */
/* what lies in the program itself (words.S): the words; and a line for the tests, put there by tools/setcfg.py */
typedef struct { const char *name; u32 at, size; } RomFile; const RomFile *rom_file(const char *name); u8 cd_start(void), cd_read(void *to, u32 at, u32 n);     /* the names are the GameCube's, whose words are on a disc */
/* the system software on the other processor (ios.c) and the buttons that it watches */
void ios_irq(void); void ios_start(void);
extern volatile u8 want_off;                            /* 1: the power button; 2: reset */
/* the pad: every change of the buttons is kept until it is asked for, however busy the program is */
#define B_LEFT 0x0001
#define B_RIGHT 0x0002
#define B_DOWN 0x0004
#define B_UP 0x0008
#define B_Z 0x0010
#define B_R 0x0020
#define B_L 0x0040
#define B_A 0x0100
#define B_B 0x0200
#define B_X 0x0400
#define B_Y 0x0800
#define B_START 0x1000
#define B_CU 0x2000                                     /* the C stick as four buttons */
#define B_CD 0x4000
#define B_CL 0x8000
#define B_CR 0x0080
typedef struct { u16 keys; s8 x, y, cx, cy; } Pad; extern volatile Pad pad_now; extern volatile u8 pad_there; u8 pad_next(u16 *keys);     /* the sticks are in keys as well */
/* the picture */
extern u8 tv_type, tv_prog, tv_wide;                    /* 0 NTSC, 1 PAL, 2 PAL-M or 60 Hz of PAL; whole pictures are wanted and the cable can carry them; the television is 16:9 */
void vi_start(void *picture, u16 h, u8 prog); void vi_show(void *picture); extern void *volatile vi_shown;    /* 720 wide, two dots in four bytes; shown from the next field on */
/* texts to the emulator (tools/emu): for the tests. A real console has nothing there */
void out(const char *f, ...);
void crash(const char *why) __attribute__((noreturn));
void main_(void);
#endif
