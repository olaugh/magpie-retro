/* The Amiga under the game: what mach/mach.h promises, and what this port needs besides. */
#ifndef AM_H
#define AM_H
#include "mach.h"
/* a key's ch: a letter always as a capital, a character, or a K68_ code; with these added */
#define MS 0x1000               /* shift was down (letters and K68_ codes only) */
#define MC 0x2000               /* Ctrl */
extern volatile u32 m_frames;   /* pictures so far, from the vertical blank interrupt */
extern u8 m_wb;                 /* started from the Workbench */
extern u32 am_args[2];          /* the shell's: address and length */
u8 m_home(const char *const *files);    /* finds the drawer that has one of them and prefixes file names with it; 0 if none has */
u8 m_there(void);               /* its disk is in the drive (one of those files can be found) */
s32 m_save2(const char *name, const void *from, u32 n, const void *more, u32 n2);       /* m_save of two pieces */
s32 m_size(const char *name);   /* a file's length, -1 if it is not there */
extern void (*m_piece)(u32 done);       /* m_read calls it after every 16 KB, if it is set */
s32 m_openfile(const char *name); s32 m_read(s32 h, void *to, u32 n); void m_closefile(s32 h);
void *m_take(u32 n, u32 kind);  /* exec's kinds: 2 chip, 4 the rest */
void m_give(void *p);           /* returns what m_alloc gave */
u32 m_had(const void *p);       /* how much that is; 0 for 0 */
u32 m_total(void);              /* free bytes in all */
void m_quiet(u8 on);            /* on: no system requesters about disks, the call just fails */
void m_ghost(const u8 *rows, u8 w, u8 h);      /* the pointer as a tile with a letter of w x h (one byte a row), or the system's again with 0 */
void m_front(void);
u8 m_nowb(void);                /* closes the Workbench's screen if it can: 1 if it did */
#endif
