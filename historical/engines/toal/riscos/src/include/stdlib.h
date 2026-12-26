#ifndef RT_STDLIB_H
#define RT_STDLIB_H
#ifndef NULL
#define NULL 0
#endif
typedef unsigned int size_t;
void *malloc(size_t n);
void exit(int code);
#endif
