/* the panel's measures on the Game Boy: 40 pixels, in 3 x 5 letters */
#define SCRW 160
#define PANX 120
#define PANW 40
#define PANH 120
#define COLS 10
#define WIDE 0
#define FONT font46
#define FONTH 6
#define GLYPH(c) (((u16)(c) << 2) + ((u16)(c) << 1))
#define ADV 4
#define PAD 1
#define ROWH 7
#define MENUH 10
#define SCOREH 11
#define HISTN 12
#ifdef DICT_CSW24
#define LEXNAME "CSW24"
#else
#define LEXNAME "NWL23"
#endif
