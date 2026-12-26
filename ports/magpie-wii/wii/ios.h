/* The system software (IOS) on the Wii's second processor: open, read, ioctl, by letters through a mailbox. From libogc2's ipc.c (zlib licence) and wiibrew's descriptions of it */
#ifndef IOS_H
#define IOS_H
#include "hw.h"
typedef struct Req { u32 cmd; s32 result; u32 fd, a[5]; void (*cb)(struct Req *); void *user; u32 state, spare[5]; } Req __attribute__((aligned(64)));   /* state: 0 free, 1 on its way, 2 answered */
typedef struct { void *p; u32 n; } Vec;                                       /* p as the other processor sees it: PHYS() */
/* These wait. Memory that is read or written there begins on 32 bytes and is handled here as far as the caches go */
s32 ios_open(const char *path, u32 mode); s32 ios_close(s32 fd); s32 ios_read(s32 fd, void *to, u32 n); s32 ios_seek(s32 fd, s32 at);
s32 ios_ioctl(s32 fd, u32 what, const void *in, u32 nin, void *to, u32 nto);
s32 ios_ioctlv(s32 fd, u32 what, u32 nin, u32 nto, Vec *v);                   /* v's memory and v itself: the caller's caches */
/* and these come back at once; cb is called by the interrupt */
void ios_send(Req *r); void ios_ioctl_(Req *r, s32 fd, u32 what, const void *in, u32 nin, void *to, u32 nto, void (*cb)(Req *)); void ios_ioctlv_(Req *r, s32 fd, u32 what, u32 nin, u32 nto, Vec *v, void (*cb)(Req *));
s32 ios_wait(Req *r);
void sys_leave(u8 how);                                                       /* 1: off; 0: back to where we came from */
#endif
