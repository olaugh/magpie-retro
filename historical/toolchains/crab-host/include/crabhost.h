/* crabhost.h - forced include for the host reference build (not period code).
   Makes the 1986 ILP32 K&R source mean the same on a 64-bit Mac:
   long is 32 bits; rand/srand are 4.3BSD libc/compat-4.1/rand.c 5.2. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#ifdef HOST_CURSES
#include <curses.h>
#endif
#define long int
static inline char *kr_calloc(unsigned n, unsigned m){ return (char*)calloc(n,m); }
static inline char *kr_malloc(unsigned n){ return (char*)malloc(n); }
#define calloc kr_calloc
#define malloc kr_malloc
static inline int bsd_putw(int w, FILE *f){ return fwrite(&w,4,1,f)==1?0:-1; }
#define putw bsd_putw
extern int bsd_randx;
#define srand(x) (bsd_randx=(x))
#define rand() ((bsd_randx = (int)((unsigned)bsd_randx*1103515245u+12345u)) & 0x7fffffff)
