/* Keys and mouse as events. in_dos.c reads the PC's; a test puts its own in with in_push */
#ifndef INPUT_H
#define INPUT_H
#include "engine.h"
#define IN_NONE 0
#define IN_KEY 1
#define IN_DOWN 2               /* the mouse button */
#define IN_UP 3
#define IN_MOVE 4
#define IN_ITEM 5               /* made by wait_event: a line of a menu or list was clicked */
#define IN_TIME 6               /* made by wait_event: the time asked for is over */
typedef struct { u8 type, key, mods; s16 x, y; } Event;        /* key: ASCII, a letter always small with mods telling of Shift; or KEY_ */
#define MOD_SHIFT 1
#define MOD_CTRL 2
#define MOD_ALT 4
#define KEY_BACK 8
#define KEY_TAB 9
#define KEY_ENTER 13
#define KEY_ESC 27
#define KEY_UP 128
#define KEY_DOWN 129
#define KEY_LEFT 130
#define KEY_RIGHT 131
#define KEY_HOME 132
#define KEY_END 133
#define KEY_PGUP 134
#define KEY_PGDN 135
#define KEY_F1 136
#define KEY_F10 137
void in_start(u8 mouse);        /* finds the mouse */
void in_screen(u16 w, u16 h);   /* the pointer's range: after each change of mode */
void in_end(void);
u8 in_get(Event *e);            /* the next event; 0 if there is none */
u8 in_ready(void);              /* is there one: quick enough to be asked between pieces of a search */
void in_push(const Event *e);
u8 in_decode(u16 code, u8 shifts, Event *e);    /* INT 16h's scan code and character, and the BIOS's shift state, as a key; 0 if it is none we know */
extern u8 in_mouse; extern s16 mx, my;          /* is there a mouse; where the pointer is */
u32 now_ms(void);
#endif
