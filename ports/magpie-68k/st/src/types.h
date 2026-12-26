/* the consoles' names for the sizes (common/engine.h has the same), for files that do not need the engine */
#ifndef TYPES68_H
#define TYPES68_H
#ifndef ENGINE_H
typedef unsigned char u8; typedef signed char s8; typedef unsigned short u16; typedef short s16;
#if defined(HOST) || defined(__LP64__)
typedef unsigned int u32; typedef int s32;
#else
typedef unsigned long u32; typedef long s32;
#endif
#endif
#endif
