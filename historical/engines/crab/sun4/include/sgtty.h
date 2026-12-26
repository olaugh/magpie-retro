/* <sgtty.h> as 4.3BSD's curses needs it. Ours: the old terminal interface of 4.3BSD and SunOS 4 (published names and numbers). */
#ifndef _SGTTY_H
#define _SGTTY_H
struct sgttyb { char sg_ispeed, sg_ospeed, sg_erase, sg_kill; short sg_flags; };
#define CBREAK 0x02
#define LCASE  0x04
#define ECHO   0x08
#define CRMOD  0x10
#define RAW    0x20
#define XTABS  0x0c00
#define CTRL(c) ('c'&037)	/* as there: needs a preprocessor that looks into quotes (cc -traditional) */
#ifndef TIOCGWINSZ
struct winsize { unsigned short ws_row, ws_col, ws_xpixel, ws_ypixel; };
#define TIOCGWINSZ 0x40087468
#endif
#endif
