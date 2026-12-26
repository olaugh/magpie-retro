/* the word graph on the Game Boy: 16 KB banks from LEXBANK up; an address is bank << 16 | $4000-$7FFF */
#include <gb/gb.h>
#define LEXBANK 8
#ifndef LVSBANK
#define LVSBANK 221
#endif
typedef u32 addr;
u16 lex_rd(addr a) NONBANKED; addr lex_child(addr a) NONBANKED; s16 lvs_at(u32 i) NONBANKED; addr lex_root(void) NONBANKED; u8 wk_at(u32 i) NONBANKED;
#define WKBANK 246
#define FIT ((Fit *)0xC180)     /* the line for the bounds, in the letters' page; the values they add are before it */
#define keepval ((s16 *)0xC170)
u8 keep_known(u8 turn) BANKED;      /* save.c: a saved analysis is not done again */
#define KNOWN(i) keep_known(i)
#define SLOW (_cpu != CGB_TYPE)
#define ENDPLAY (_cpu == CGB_TYPE ? 100 : 48)
#define ENDREVIEW (_cpu == CGB_TYPE ? 100 : 48)
#define BAGPLAYS 8     /* one tile in the bag: plays to compare, and the seconds they may take */
#define BAGTIME 120
#define LOWTIME (_cpu == CGB_TYPE ? 45 : 90)      /* seconds: under this a blank becomes one letter, under twice it may be four more than the rack's, three times eight */
#define WK_AT(i) wk_at(i)
addr arc(addr a, u8 l, u8 *acc) NONBANKED; u32 accepting(addr a) NONBANKED; u32 letters_at(addr a) NONBANKED;
#define RD(a) lex_rd(a)
#define CHILD(a, w) lex_child(a)
#define NEXT(a, w) ((a) + ((w) & 0x8000u ? 4 : 2))
#define ROOT lex_root()
#define LEAF(i) lvs_at(i)
/* leaves_c, in leavesgb.s, and what it shares with C at fixed places */
#define rtile ((u8 *)0xC680)
#define bestleave ((s16 *)0xC690)
#define full (*(u8 *)0xC6A0)
#define poolw ((s16 *)0xC6B0)
#define lval ((s16 *)0xC700)
extern const u8 lvs_bank; void leaves_gb(u8 pool) NONBANKED;
#define LEAVES(p) leaves_gb(p)
#define FASTARC
