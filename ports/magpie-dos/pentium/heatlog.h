/* What the test build writes to HEAT.LOG for host/heatcheck.c: a heat map as the program has it, and the game it belongs to */
#define HLOG 0x48454154UL
typedef struct { u32 magic, size; u8 lex, map, you, turn; Game g; Heat h; } HeatLog;
