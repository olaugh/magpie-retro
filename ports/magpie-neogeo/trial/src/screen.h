/* the panel's measures. LAYOUT 1: squares of 14 pixels, the rack in the panel; 2: squares of 13, a large rack under the board. Nothing that matters is outside the middle 304 columns: many televisions do not show the rest */
#define SCRW 320
#if LAYOUT == 1
#define PANX 227
#define PANH 144
#define COLS 16
#define WIDE 0
#define HISTN 9
#else
#define PANX 212
#define PANH 186
#define COLS 19
#define WIDE 1
#define HISTN 14
#endif
#define PANW (SCRW - PANX)
#define SEENW (312 - PANX)      /* of it surely seen */
#define FONT font58
#define FONTH 8
#define GLYPH(c) ((u16)(c) << 3)
#define ADV 5
#define PAD 3
#define ROWH 9
#define MENUH 11
#define SCOREH 17
#ifndef LEXNAME
#define LEXNAME "CSW24"
#endif
