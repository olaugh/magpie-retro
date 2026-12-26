/* The Jaguar as this program uses it: jag.c gives it to the rest. Register facts from Atari's Technical Reference as the Virtual Jaguar project has distilled it (dl/vj/docs/jtrm-*.md) */
#ifndef JAG_HW_H
#define JAG_HW_H
#include "engine.h"
#define R16(a) (*(volatile u16 *)(a))
#define R32(a) (*(volatile u32 *)(a))
/* where things are in the 2 MB. The program with its variables from $4000 to $70000 at most (cart.ld) */
#define FRONT 0x70000UL         /* the picture shown, 320 x 240 x 16 bits */
#define BACK 0x95800UL          /* and the one drawn in: jag/video.c */
#define GRAPH 0xBB000UL         /* the words of the lexicon in use, linked for this place (tools/mkrom.py) */
#define GRAPHSIZE 0xAD400UL     /* CSW24's 708,460 bytes */
#define PRES 21600              /* the search's work space, 20 bytes each */
#define WORK (GRAPH + GRAPHSIZE)
#define LATER (WORK + PRES * 20UL)      /* the heat maps, and what the two fast processors need */
#define RAMTOP 0x1FE000UL       /* the stack is above */
extern volatile u32 fields;     /* pictures since the start */
extern u16 lines_;              /* half lines a picture has */
u32 halves(void);               /* time in half lines, 31.8 millionths of a second: for measuring */
u32 now_ms(void);
/* the pad: every change of its buttons is kept until it is asked for */
#define B_UP 0x000001UL
#define B_DOWN 0x000002UL
#define B_LEFT 0x000004UL
#define B_RIGHT 0x000008UL
#define B_STAR 0x000010UL
#define B_7 0x000020UL
#define B_4 0x000040UL
#define B_1 0x000080UL
#define B_0 0x000100UL
#define B_8 0x000200UL
#define B_5 0x000400UL
#define B_2 0x000800UL
#define B_HASH 0x001000UL
#define B_9 0x002000UL
#define B_6 0x004000UL
#define B_3 0x008000UL
#define B_A 0x010000UL
#define B_B 0x020000UL
#define B_C 0x040000UL
#define B_OPTION 0x080000UL
#define B_PAUSE 0x100000UL
u8 pad_next(u32 *b);
/* the cartridge's serial memory of 64 words, for the settings */
void ee_read(u16 *to, u8 n); void ee_write(const u16 *from, u8 n);
void jag_start(void); void blit_wait(void);
void blit_fill(u32 base, u16 x, u16 y, u16 w, u16 h, u16 c);     /* in a picture 320 wide */
void blit_copy(u32 to, u32 from, u16 x, u16 y, u16 w, u16 h);    /* the same place of both; x and w multiples of 4 */
#endif
