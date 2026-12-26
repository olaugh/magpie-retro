/* A small C library for Arthur and RISC OS: just what scrab.c calls, on documented SWIs only.
 *
 * It is written for this project, in place of Acorn's ANSI C library, which is not free. Nothing in it
 * takes part in the playing of the game. Names of files are passed to the OS as they are: "w.2" is file
 * 2 in directory w, "board.init" is file init in directory board, as they were for the author. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void os_writec(int c), os_newline(void), os_byte(int a, int x, int y), os_exit(void);
extern int os_find(int op, const char *name), os_gbpb(int op, int handle, void *buf, int n);
extern int os_readline(char *buf, int max);

enum { CONSOLE = -1, BUFSIZE = 1024, NFILES = 4 };

struct rt_file {
  int handle;                   /* 0 closed, CONSOLE, or an OS file handle */
  int writing, pos, len, eof, back;
  unsigned char *buf;
};

static unsigned char linebuf[258], filebuf[NFILES][BUFSIZE];
static struct rt_file files[NFILES];
struct rt_file rt_stdin = { CONSOLE, 0, 0, 0, 0, EOF, linebuf };
struct rt_file rt_stdout = { CONSOLE, 1, 0, 0, 0, EOF, 0 };
struct rt_file rt_stderr = { CONSOLE, 1, 0, 0, 0, EOF, 0 };

/* ---- memory ---- */

extern char __zi_end[];
char *__mem_limit;
static char *heap;

void *malloc(size_t n)
{
  char *p;
  if (heap == NULL) heap = __zi_end;
  n = (n + 7) & ~7u;
  if (n > (size_t) (__mem_limit - heap)) return NULL;
  p = heap;
  heap += n;
  return p;
}

void *memcpy(void *to, const void *from, size_t n)
{
  char *d = to;
  const char *s = from;
  if ((((unsigned) d | (unsigned) s) & 3) == 0)
    for (; n >= 4; n -= 4, d += 4, s += 4) *(int *) d = *(const int *) s;
  while (n-- > 0) *d++ = *s++;
  return to;
}

void *memset(void *to, int c, size_t n)
{
  char *d = to;
  while (n-- > 0) *d++ = c;
  return to;
}

/* ---- files ---- */

static void put_flush(FILE *f)
{
  if (f->pos > 0 && os_gbpb(2, f->handle, f->buf, f->pos) != 0) {
    fprintf(stderr, "Write error\n");
    exit(1);
  }
  f->pos = 0;
}

FILE *fopen(const char *name, const char *mode)
{
  int i, h;
  struct rt_file *f = files;
  for (; f->handle != 0; f++)
    if (f == files + NFILES - 1) return NULL;
  h = os_find(mode[0] == 'w' ? 0x80 : 0x40, name);
  if (h <= 0 && mode[0] == 'r') {
    /* The word lists do not fit on one 800K disc. !Run can set ScrabbleWords$Path to a second one, and
     * RISC OS then asks for that disc by name. */
    static const char where[] = "ScrabbleWords:";
    char elsewhere[64];
    memcpy(elsewhere, where, sizeof where);
    for (i = 0; name[i] != 0 && i < 40; i++) elsewhere[sizeof where - 1 + i] = name[i];
    elsewhere[sizeof where - 1 + i] = 0;
    h = os_find(0x40, elsewhere);
  }
  if (h <= 0) {
    /* scrab.c does not look at the result, so say it here */
    fprintf(stderr, "Can't open %s\n", name);
    exit(1);
  }
  f->handle = h;
  f->writing = mode[0] == 'w';
  f->pos = f->len = f->eof = 0;
  f->back = EOF;
  f->buf = filebuf[f - files];
  return f;
}

int fclose(FILE *f)
{
  if (f->handle == CONSOLE || f->handle == 0) return 0;
  if (f->writing) put_flush(f);
  os_find(0, (const char *) f->handle);
  f->handle = 0;
  return 0;
}

int fgetc(FILE *f)
{
  int left;
  if (f->back != EOF) {
    left = f->back;
    f->back = EOF;
    return left;
  }
  if (f->pos == f->len) {
    if (f->eof) return EOF;
    f->pos = f->len = 0;
    if (f->handle == CONSOLE) {
      left = os_readline((char *) f->buf, 255);
      if (left < 0) {
        os_byte(126, 0, 0);     /* acknowledge Escape */
        fprintf(stderr, "\nEscape\n");
        exit(1);
      }
      f->buf[left] = '\n';
      f->len = left + 1;
    } else {
      left = os_gbpb(4, f->handle, f->buf, BUFSIZE);
      if (left < 0) {
        fprintf(stderr, "Read error\n");
        exit(1);
      }
      f->len = BUFSIZE - left;
      if (f->len == 0) {
        f->eof = 1;
        return EOF;
      }
    }
  }
  return f->buf[f->pos++];
}

int ungetc(int c, FILE *f) { return f->back = c; }

int fputc(int c, FILE *f)
{
  if (f->handle == CONSOLE) {
    if (c == '\n') os_newline(); else os_writec(c);
  } else {
    if (f->pos == BUFSIZE) put_flush(f);
    f->buf[f->pos++] = c;
  }
  return c;
}

int getchar(void) { return fgetc(stdin); }
int putchar(int c) { return fputc(c, stdout); }

void exit(int code)
{
  int i;
  (void) code;
  for (i = 0; i < NFILES; i++) fclose(&files[i]);
  os_exit();
}

/* ---- formatted output and input: %d %x %c %s, with a precision for %s ---- */

static void number(FILE *f, unsigned n, unsigned base)
{
  char d[12];
  int i = 0;
  do {
    d[i++] = "0123456789abcdef"[n % base];
    n /= base;
  } while (n != 0);
  while (i > 0) fputc(d[--i], f);
}

static void format(FILE *f, const char *fmt, va_list ap)
{
  int c, n, most;
  const char *s;
  while ((c = *fmt++) != 0) {
    if (c != '%') {
      fputc(c, f);
      continue;
    }
    most = 0x7fffffff;
    c = *fmt++;
    if (c == '.')
      for (most = 0, c = *fmt++; c >= '0' && c <= '9'; c = *fmt++) most = most * 10 + c - '0';
    switch (c) {
    case 'd':
      n = va_arg(ap, int);
      if (n < 0) fputc('-', f);
      number(f, n < 0 ? 0u - n : n, 10);
      break;
    case 'x': number(f, va_arg(ap, unsigned), 16); break;
    case 'c': fputc(va_arg(ap, int), f); break;
    case 's':
      for (s = va_arg(ap, const char *); most-- > 0 && *s != 0; s++) fputc(*s, f);
      break;
    default: fputc(c, f);
    }
  }
}

int printf(const char *fmt, ...)
{
  va_list ap;
  va_start(ap, fmt);
  format(stdout, fmt, ap);
  va_end(ap);
  return 0;
}

int fprintf(FILE *f, const char *fmt, ...)
{
  va_list ap;
  va_start(ap, fmt);
  format(f, fmt, ap);
  va_end(ap);
  return 0;
}

/* the one format scrab.c uses is "%d" */
int fscanf(FILE *f, const char *fmt, ...)
{
  va_list ap;
  int c, n = 0, neg = 0, digits = 0;
  (void) fmt;
  do c = fgetc(f); while (c == ' ' || c == '\n');
  if (c == '-') neg = 1, c = fgetc(f);
  for (; c >= '0' && c <= '9'; c = fgetc(f), digits++) n = n * 10 + c - '0';
  ungetc(c, f);
  if (digits == 0) return c == EOF ? EOF : 0;
  va_start(ap, fmt);
  *va_arg(ap, int *) = neg ? -n : n;
  va_end(ap);
  return 1;
}

void rt_stack_overflow(void)
{
  fprintf(stderr, "Stack overflow\n");
  exit(1);
}
