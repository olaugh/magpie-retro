/* The Nintendo 64 without an SDK: what sys.c gives to the rest. Hardware facts from libdragon (Unlicense) and the n64brew wiki */
#ifndef N64_HW_H
#define N64_HW_H
#include <stddef.h>
#include "engine.h"
typedef unsigned long long u64; typedef long long s64;
#define REG(a) (*(volatile u32 *)(a))
#define PHYS(p) ((u32)(p) & 0x1FFFFFFF)
#define UNCACHED(p) ((void *)((u32)(p) | 0x20000000))
#define ALIGN16 __attribute__((aligned(16)))
extern u32 ram_size, ram_top; extern u8 tv_type;        /* 0 PAL, 1 NTSC, 2 PAL-M */
/* memory: from the end of the program up, never given back but to a mark */
void *room(u32 n); u32 room_left(void); u32 room_mark(void); void room_back(u32 mark);
/* time: COUNT runs at half the processor's clock */
static inline u32 count_(void) { u32 c; __asm__ volatile("mfc0 %0, $9" : "=r"(c)); return c; }
u64 count64(void); u32 now_us(void), now_ms(void);
#define COUNTS_US(c) ((u32)((u64)(c) * 64 / 3000))
extern volatile u32 fields;                             /* pictures sent by the video chip since the start */
/* caches */
void cache_out(const void *p, u32 n);                   /* what the processor has written goes to memory, for a chip that reads it */
void cache_drop(void *p, u32 n);                        /* forgotten: a chip has written there. Whole lines of 16 bytes */
/* the cartridge */
void pi_read(void *to, u32 rom, u32 n);                 /* waits. to on 16 bytes; rom even */
void pi_begin(void *to, u32 rom, u32 n); void pi_wait(void); u8 pi_busy(void);
void sram_read(void *to, u32 at, u32 n), sram_write(const void *from, u32 at, u32 n);
typedef struct { char name[16]; u32 at, size, spare[2]; } RomFile; const RomFile *rom_file(const char *name);   /* from tools/mkrom.py's list */
/* the pad: every change of the buttons is kept until it is asked for, however busy the program is */
#define B_A 0x8000
#define B_B 0x4000
#define B_Z 0x2000
#define B_START 0x1000
#define B_UP 0x0800
#define B_DOWN 0x0400
#define B_LEFT 0x0200
#define B_RIGHT 0x0100
#define B_L 0x0020
#define B_R 0x0010
#define B_CU 0x0008
#define B_CD 0x0004
#define B_CL 0x0002
#define B_CR 0x0001
typedef struct { u16 keys; s8 x, y; } Pad; extern volatile Pad pad_now; extern volatile u8 pad_there;
u8 pad_next(u16 *keys);                                 /* the next state of the buttons that has not been seen; the stick is four of them as well */
/* the picture */
void vi_start(void *picture, u16 w, u16 h, u8 steady);  /* steady: 240 lines without interlace */
void vi_show(void *picture); extern void *volatile vi_shown;    /* from the next field on */
/* the drawing chip */
void rdp_run(const void *from, const void *to); void rdp_wait(void); extern volatile u8 rdp_busy;
/* texts to a debugger (ISViewer): for the tests */
void out(const char *f, ...);
void crash(const char *why) __attribute__((noreturn));
void main_(void);
#endif
