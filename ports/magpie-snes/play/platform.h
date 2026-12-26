/* the word graph on the Super NES: 24-bit addresses, read by hw.s; the parameters it and C share */
typedef u32 addr;
#define LEXBASE 0xC10000UL
#ifdef DICT_CSW24             /* a 6 MB cartridge (ExHiROM): the end of the word graph, the leaves and the players' words are in banks $41 up */
#define LVSBASE 0x4A0000UL
#define WKBASE 0x510000UL
#else
#define LVSBASE 0xF60000UL
#define WKBASE 0xFE0000UL
#endif
#define ENDPLAY 100
#define BAGPLAYS 8      /* one tile in the bag: plays to compare, and the seconds they may take */
#define BAGTIME 120
#define LOWTIME 45      /* seconds: under this a blank becomes one letter, under twice it may be four more than the rack's, three times eight */
#define FIT ((Fit *)0x310)      /* the line for the bounds, in a letter's page; the values they add are after it */
#define keepval ((volatile s16 *)0x390)
#define WK_AT(i) ((u8)lex_rd(WKBASE + (i)))
typedef struct { u16 a; u8 bank, x; u16 p3, p4, p5, p6, p7, p8; u16 dx, dy, dw, dh, dc; } Par;
#define PAR ((volatile Par *)0x1E00)
#define PARW ((volatile u16 *)0x1E00)
#define HW(n) __asm__ volatile(".byte 0x22, %0, 0x80, 0xC0" :: "i"(4 * (n)) : "a", "x", "y", "c", "v", "memory")
/* the compiler's own 65816 mode writes to bank 0 at times, so C is built for the 65C02 and jsl spelled out */
/* the search calls back into C */
#define HWG(n) __asm__ volatile(".byte 0x22, %0, 0x80, 0xC0" :: "i"(4 * (n)) : "a", "x", "y", "c", "v", "memory", "rc2", "rc3", "rc4", "rc5", "rc6", "rc7", "rc8", "rc9", "rc10", "rc11", "rc12", "rc13", "rc14", "rc15", "rc16", "rc17", "rc18", "rc19")
u16 lex_rd(addr a); addr lex_child(addr a, u16 w); s16 lvs_at(u32 i); addr arc(addr a, u8 l, u8 *acc); u32 accepting(addr a); u32 letters_at(addr a);
#define RD(a) lex_rd(a)
#define CHILD(a, w) lex_child(a, w)
#define NEXT(a, w) ((a) + ((w) & 0x8000u ? 4 : 2))
#define ROOT lex_child(LEXBASE, lex_rd(LEXBASE))
#define LEAF(i) lvs_at(i)
/* leaves_c, in hw.s, and what it shares with C at fixed places */
#define lval ((s16 *)0xF400)
#define bestleave ((s16 *)0xF800)
#define rtile ((u8 *)0xF810)
#define full (*(u8 *)0xF818)
#define poolw ((s16 *)0xF820)
#define LEAVES(p) { PAR->p3 = (p); PAR->p4 = nrack; PAR->p5 = LVSBASE >> 16; HW(12); }
u8 keep_known(u8 turn);             /* keep.c: a saved analysis is not done again */
#define KNOWN(i) keep_known(i)
#define FASTARC
#define EXCHANGED "\1\2"        /* two signs, exch, as wide as a coordinate (words.c) */
