/* printw and friends of 4.3BSD's curses, written again: the originals build a FILE by hand and
   walk the arguments through a pointer; neither works with this stdio and SPARC's registers. */
#include <stdarg.h>
#include "curses.ext"
int _sprintw(WINDOW *w, char *f, va_list a) { char b[512]; vsprintf(b, f, a); return waddstr(w, b); }
int printw(char *f, ...) { int r; va_list a; va_start(a, f); r = _sprintw(stdscr, f, a); va_end(a); return r; }
int wprintw(WINDOW *w, char *f, ...) { int r; va_list a; va_start(a, f); r = _sprintw(w, f, a); va_end(a); return r; }
int mvprintw(int y, int x, char *f, ...)
{ int r; va_list a; va_start(a, f); r = wmove(stdscr, y, x) == OK ? _sprintw(stdscr, f, a) : ERR; va_end(a); return r; }
int mvwprintw(WINDOW *w, int y, int x, char *f, ...)
{ int r; va_list a; va_start(a, f); r = wmove(w, y, x) == OK ? _sprintw(w, f, a) : ERR; va_end(a); return r; }
