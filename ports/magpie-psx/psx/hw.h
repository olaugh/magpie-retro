/* The PlayStation without an SDK: what sys.c gives to the rest. Hardware facts from psx-spx (Martin Korth and others) and ps1-bare-metal (spicyjpeg, MIT) */
#ifndef PSX_HW_H
#define PSX_HW_H
#include <stddef.h>
#include "engine.h"
typedef unsigned long long u64; typedef long long s64;
#define R32(a) (*(volatile u32 *)(0x1F800000 | (a)))
#define R16(a) (*(volatile u16 *)(0x1F800000 | (a)))
#define R8(a) (*(volatile u8 *)(0x1F800000 | (a)))
/* memory: from the end of the program up, never given back but to a mark; and what the BIOS had below the program */
void *room(u32 n); u32 room_left(void); u32 room_mark(void); void room_back(u32 mark); void *low_room(u32 n); u32 low_left(void);
/* time: a counter of 33.8688 MHz / 8 */
#define CLOCK_HZ 33868800u
u64 count64(void); u32 now_us(void), now_ms(void);
extern volatile u32 fields;                             /* pictures sent since the start */
extern void (*volatile at_field)(void);                 /* called in the picture's interrupt */
/* the disc: whole sectors come by interrupt. Files are those of tools/mkdisc.py's list */
typedef struct { char name[16]; u32 at, size, spare[2]; } RomFile; const RomFile *rom_file(const char *name);
u8 cd_start(void);                                      /* 0: no disc, or no answer */
void cd_begin(void *to, u32 at, u32 n); extern volatile u32 cd_got; extern volatile u8 cd_state;        /* n bytes from sector at on; cd_got: how many are there; cd_state: 0 done, 1 reads, 2 failed */
u8 cd_wait(void); u8 cd_read(void *to, u32 at, u32 n); void cd_stop(void); extern u32 cd_again;       /* 1 if all is well; cd_again: sectors that had to be read again */
/* the pad: every change of the buttons is kept until it is asked for, however busy the program is. Bits as the pad sends them, 1 pressed */
#define B_SELECT 0x0001
#define B_START 0x0008
#define B_UP 0x0010
#define B_RIGHT 0x0020
#define B_DOWN 0x0040
#define B_LEFT 0x0080
#define B_L2 0x0100
#define B_R2 0x0200
#define B_L1 0x0400
#define B_R1 0x0800
#define B_TRI 0x1000
#define B_O 0x2000
#define B_X 0x4000
#define B_SQ 0x8000
extern volatile u16 pad_now; extern volatile u8 pad_there; u8 pad_next(u16 *keys);
/* memory cards: 1024 sectors of 128 bytes. 0 all well, else what is wrong */
#define CARD_NONE 1
#define CARD_BAD 2
u8 card_read(u8 slot, u16 sector, u8 *to), card_write(u8 slot, u16 sector, const u8 *from);
/* the video chip */
#define GP0 R32(0x1810)
#define GP1 R32(0x1814)
void gpu_wait(void);                                    /* until the lists sent are done */
void gpu_list(const void *list);                        /* a linked list goes out by DMA */
void gpu_latch(const void *list, u16 line); u8 gpu_busy(void);       /* the same when the beam is past this line of the second half picture; is one waiting or under way? */
void gpu_load(const void *from, u16 x, u16 y, u16 w, u16 h);     /* w x h dots of 16 bits into the video memory */
void gpu_fetch(void *to, u16 x, u16 y, u16 w, u16 h);
/* the drawing's flag for tests */
void out(const char *f, ...);                           /* texts to a debugger's port (PCSX-Redux's, 1F802080): for the tests */
void crash(const char *why) __attribute__((noreturn));
void main_(void);
extern void on_stack(void *f, u32 a, u32 b, u32 top), flush_code(void);
#endif
