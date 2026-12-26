#ifndef PSX_LIBC_H
#define PSX_LIBC_H
#include <stddef.h>
#include <stdarg.h>
void *memcpy(void *, const void *, size_t); void *memmove(void *, const void *, size_t); void *memset(void *, int, size_t); int memcmp(const void *, const void *, size_t);
size_t strlen(const char *); char *strcpy(char *, const char *); char *strncpy(char *, const char *, size_t); char *strcat(char *, const char *); int strcmp(const char *, const char *); int strncmp(const char *, const char *, size_t); char *strchr(const char *, int);
int vsprintf(char *, const char *, va_list); int sprintf(char *, const char *, ...);
#endif
