#ifndef SCRW
#define SCRW 320
#endif
#define PANX 200
#define PANW (SCRW - PANX)
#define PANH (SCRW == 320 ? 195 : 186)
#define COLS ((PANW - 4) / 5)
#define WIDE (COLS > 15)
#define FONT font58
#define FONTH 8
#define GLYPH(c) ((u16)(c) << 3)
#define ADV 5
#define PAD (SCRW == 320 ? 4 : 2)
#define ROWH 9
#define MENUH 12
#define SCOREH 17
#define HISTN (SCRW == 320 ? 15 : 14)
#ifndef LEXNAME
#define LEXNAME "NWL23"
#endif
