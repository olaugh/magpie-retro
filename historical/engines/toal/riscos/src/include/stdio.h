#ifndef RT_STDIO_H
#define RT_STDIO_H
#ifndef NULL
#define NULL 0
#endif
#define EOF (-1)
typedef struct rt_file FILE;
extern FILE rt_stdin, rt_stdout, rt_stderr;
#define stdin  (&rt_stdin)
#define stdout (&rt_stdout)
#define stderr (&rt_stderr)
FILE *fopen(const char *name, const char *mode);
int fclose(FILE *f);
int fgetc(FILE *f);
int ungetc(int c, FILE *f);
int fputc(int c, FILE *f);
int getchar(void);
int putchar(int c);
int printf(const char *fmt, ...);
int fprintf(FILE *f, const char *fmt, ...);
int fscanf(FILE *f, const char *fmt, ...);
#endif
