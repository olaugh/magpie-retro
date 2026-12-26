/* A copy of tools/mach/mach.h (24 December 2026). Added: scan and mod in Event, m_waiting, m_200, m_loadp, m_release, m_hard; E_KEY's ch is as before.
   What a program needs of the machine: a screen, keys, the mouse, files, time. st.c and amiga.c supply it. */
#ifndef MACH_H
#define MACH_H
#include "types.h"
#include "surf.h"
/* screens */
#define S_HIGH 0                /* ST, monochrome monitor: 640x400, 2 colors */
#define S_MED 1                 /* ST, color: 640x200, 4 */
#define S_LOW 2                 /* ST, color: 320x200, 16 */
#define S_HIRES 3               /* Amiga: 640x256 (NTSC 640x200), 1 to 4 planes */
#define S_LACE 4                /* Amiga: 640x512 (640x400) interlaced */
extern Surf scr;                /* the screen that is open: draw/surf.h */
extern u8 m_hz;                 /* pictures a second: 50, 60, or 71 on the monochrome monitor */
extern u8 m_amiga;
u8 m_init(void);                /* 0 if this machine will not do */
void m_exit(void);              /* everything as it was */
u8 m_modes(void);               /* a bit for each screen the machine and its monitor have */
u8 m_open(u8 mode, u8 planes);  /* planes: 0 as many as the mode likes. The screen is clear */
void m_close(void);
void m_palette(const u16 *rgb, u8 n);           /* 0RGB, four bits each; an ST keeps the upper three */
/* events */
#define E_NONE 0
#define E_KEY 1                 /* ch: the character, or one of the K68_ codes */
#define E_DOWN 2                /* a mouse button pressed: b 0 left, 1 right; x, y */
#define E_UP 3
#define E_MOVE 4
typedef struct { u8 type, b; u16 ch; s16 x, y; u8 scan, mod; } Event;     /* mod, of a key: */
#define MOD_SHIFT 1
#define MOD_CTRL 2
#define MOD_CAPS 4
u8 m_waiting(void);             /* a key or a mouse button is waiting: very quick */
u32 m_200(void);                /* a 200 Hz count, very quick */
#define K68_UP 0x101
#define K68_DOWN 0x102
#define K68_LEFT 0x103
#define K68_RIGHT 0x104
#define K68_F1 0x111            /* to K68_F1 + 9 */
#define K68_HELP 0x121
#define K68_UNDO 0x122
#define K68_HOME 0x123
u8 m_event(Event *e);           /* without waiting; 0 if there is none */
void m_vsync(void);
/* time: a counter that always runs, m_tick of them a second. ST: 38400; Amiga: a picture line, 15625 (NTSC 15734) */
u32 m_time(void); extern u32 m_tick; u32 m_ms(u32 ticks);
/* files and memory */
s32 m_load(const char *name, void *to, u32 max);        /* bytes read, or -1 */
s32 m_save(const char *name, const void *from, u32 n);
s32 m_size(const char *name);    /* a file's length, or -1 */
s32 m_loadp(const char *name, void *to, u32 max, void (*step)(u32 n));     /* in pieces, step told how far */
u8 m_hard(void);                /* the program is on a hard disk: writing is quick */
void m_release(void *p); s32 m_openp(const char *name), m_readp(s32 h, void *to, u32 n); void m_closep(s32 h);
void *m_alloc(u32 n, u8 chip); u32 m_free(void);        /* given back at the end; the largest piece that is free */
/* the log (log.c), which the robot reads from memory: every 1 KB or more of it a program can lose, never its time */
void t_init(void); void t_str(const char *s); void t_num(s32 n); void t_hex(u32 n); void t_nl(void); void t_end(void); void t_pointer(s16 x, s16 y);
#endif
