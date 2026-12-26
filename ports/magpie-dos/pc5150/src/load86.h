/* The engine's tables: the words (host/mkpack.cpp's .pdw) and the leaves (host/mklv8.py's .lv8). Each is one file, or several parts of it on several floppies */
#ifndef LOAD86_H
#define LOAD86_H
#include "engine.h"
/* parts: file names one after the other, the last 0. ask, if not 0, is called when a part is not there, so that the floppy can be changed: 0 gives up.
   0 when all is well, 1 no memory, 2 no file, 3 not the right file. work: the bytes of the table of beginnings, up to 65520: more is quicker with blanks; 0: tables_work gets it later */
typedef u8 (*Ask)(const char *part);
u8 tables_words(const char *const *parts, Ask ask, u16 work);
u8 tables_leaves(const char *name, Ask ask);
u8 opened(const char *name, int *handle);
extern u16 tables_sum; void tables_free(void); u16 tables_work(u16 most); extern void (*tables_tell)(u16 kb);
#endif
