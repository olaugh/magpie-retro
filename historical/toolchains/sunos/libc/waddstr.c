/* SunOS had waddstr() as a function; NetBSD 1.0's curses.h only as a macro. */
#include <curses.h>
#include <string.h>
int waddstr(w, s) WINDOW *w; const char *s; { return __waddbytes(w, s, strlen(s), 0); }
