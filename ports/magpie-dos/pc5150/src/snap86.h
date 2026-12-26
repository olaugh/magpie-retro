/* What the test build writes down for host/check86.c. Everything is where it would be with members of 4 bytes at 4: head, the game, the play wanted, haswant and 3, sim and 2, six plays */
#define SNAP 0x4D473531UL
typedef struct { u32 magic; u8 kind, you, plies, blanktry, endtry, lex, style, mode; u16 endlim, endrev, size, cut; u32 board; } Snaphead;
/* kind: 'T' a turn or two were played; 'R' the review has gone over all turns; 'J' and simulated them; 'S' a simulation; 'E' the game's end */
