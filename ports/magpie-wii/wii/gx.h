/* The drawing chip (GX) without an SDK: registers and the pipe that commands go through. Meanings from Dolphin's VideoCommon (BPMemory.h, CPMemory.h, XFMemory.h) and libogc2's gx.c (zlib licence) */
#ifndef GX_H
#define GX_H
#include "hw.h"
#define PIPE8 (*(volatile u8 *)0xCC008000)
#define PIPE16 (*(volatile u16 *)0xCC008000)
#define PIPE32 (*(volatile u32 *)0xCC008000)
#define PIPEF (*(volatile float *)0xCC008000)
static inline void bp(u32 v) { PIPE8 = 0x61; PIPE32 = v; }
static inline void cpw(u8 r, u32 v) { PIPE8 = 0x08; PIPE8 = r; PIPE32 = v; }
static inline void xf(u16 r, u32 v) { PIPE8 = 0x10; PIPE32 = r; PIPE32 = v; }
static inline void xfn(u16 r, u8 n) { PIPE8 = 0x10; PIPE32 = (u32)(n - 1) << 16 | r; }     /* n words follow */
void gx_init(void);
u8 gx_idle(void); void gx_wait(void);                   /* has everything been drawn? wait for it, half a second at most */
void gx_end(void);                                      /* the end of a frame: sends what is left in the pipe */
typedef struct { void *at; u16 w, h; u8 fmt, wrap, linear; } Tex;
#define TF_I8 1
#define TF_565 4
#define TF_RGBA8 6
void gx_tex(u8 map, const Tex *t); void gx_newtex(void);        /* newtex: textures in memory have changed */
void gx_vp(int w, int h);                               /* so many dots of the chip's own memory, from its upper left corner, are drawn to; */
void gx_ortho(float x, float y, float w, float h);      /* and this part of the picture fills them */
void gx_scissor(int x, int y, int w, int h);            /* dots of the chip's memory */
void gx_mtx(u8 slot, const float m[12]); void gx_nrm(u8 slot, const float m[9]); void gx_use(u8 slot);
/* what is drawn how */
enum { M_NONE, M_PIC, M_DARK, M_PLAIN, M_LIT, M_ADD, M_PICA }; void gx_mode(u8 m); void gx_konst(u8 r, u8 g, u8 b, u8 a);
#define Z_OFF 0
#define Z_ON 1
#define Z_ASK 2                 /* hidden by what is nearer, but hides nothing itself */
void gx_z(u8 on); void gx_shut(u8 way);                 /* 0 both sides, 1 only those that face the eye */
void gx_quad(float x, float y, float w, float h, float z, float s0, float t0, float s1, float t1);
void gx_copytex(void *to, int x, int y, int w, int h, u32 fmt, u16 stride, u8 half, u8 clear);  /* fmt: a TF_, or CTF_R8 */
#define CTF_R8 8
void gx_copyxfb(void *to, u8 soft, int w, u16 stride, u8 clear);
void gx_light(u8 n, float x, float y, float z, float hx, float hy, float hz, u32 rgba, float a0, float a1, float a2, float k0, float k1, float k2); void gx_ambient(u32 a, u32 mat);
void gx_call(const void *list, u32 n);
#endif
