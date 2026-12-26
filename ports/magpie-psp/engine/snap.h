/* What the test build writes down for host/check.c: the game and what MAGPIE's last turn was allowed */
#define SNAP 0x4D475032UL
typedef struct { u32 magic; u8 kind, you, level, plies, blanktry, bagtry, bagdone, endtry, map, lex, style, mode; u16 endlim, nseed, endrev, size; u32 board; Game g; Play want; u8 haswant, spare[3]; Sim sim; Play arm[16]; } Snap;
/* kind: 'T' a turn or two were played; 'R' the review has gone over all turns; 'J' and simulated them; 'S' a simulation; 'E' the game's end */
