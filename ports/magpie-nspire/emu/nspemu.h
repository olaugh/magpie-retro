/* A machine for programs of the CX II port: an ARM926EJ-S (ARMv5TE, ARM and Thumb) running one user program, its cycles counted. README.md says how a program talks to it. */
#ifndef NSPEMU_H
#define NSPEMU_H
#include <stdint.h>
#include <stdio.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct M M;
typedef struct {
  uint32_t base, size;          /* the RAM: 0x10000000, 64 MB */
  uint32_t mhz, hz;             /* 396; frames a second, 60 */
  uint32_t ikb, dkb, ways;      /* caches: 16, 8, 4; lines are always 32 bytes; 0 KB: everything misses nothing (a perfect cache) */
  uint32_t lat, word, wr;       /* RAM, in CPU cycles: the first word of a line, each further one, a single write */
  uint32_t tlb;                 /* bytes a page of the MMU maps, 0: no TLB misses. 64 entries, 2 ways */
  uint32_t svc;                 /* what a hook costs */
  uint32_t disk;                /* cycles for a byte of a file */
  uint32_t blit;                /* 0 free, 1 copied line by line, 2 turned by 90 degrees pixel by pixel, as Ndless does for screens mounted on edge */
  uint32_t pc_every;            /* profile: note the pc every so many cycles, 0 off */
  int quiet;                    /* drop what the program prints */
  const char *dir; int writable;    /* where the program's files are */
} EmuCfg;
enum { EMU_RUNNING, EMU_EXIT, EMU_FAULT };
void emu_defaults(EmuCfg *c);
M *emu_new(const EmuCfg *c);
void emu_free(M *m);
int emu_load(M *m, const char *elf);                            /* 0 good; also resets. ELF only */
int emu_frames(M *m, int n);                                    /* runs to the start of the nth frame from now; returns EMU_... */
int emu_until(M *m, uint64_t cycle);
void emu_keys(M *m, uint64_t keys);                             /* held from now on */
uint64_t emu_cycles(const M *m); uint64_t emu_idle(const M *m); /* all, and those slept away */
long emu_frame(const M *m); uint32_t emu_blits(const M *m); uint32_t emu_pc(M *m); uint32_t emu_reg(const M *m, int r);
int emu_state(const M *m); int emu_code(const M *m); const char *emu_why(const M *m);
int emu_sym(const M *m, const char *name, uint32_t *a);         /* 1 if there is such a symbol */
const char *emu_near(const M *m, uint32_t a, uint32_t *off);    /* the function an address is in */
int emu_symfile(const M *m, const char *file);                  /* "name hexaddress" lines, as robot.c reads them */
int emu_r8(M *m, uint32_t a); uint32_t emu_r16(M *m, uint32_t a); uint32_t emu_r32(M *m, uint32_t a); void emu_w8(M *m, uint32_t a, int v);
void *emu_at(M *m, uint32_t a, uint32_t n);                     /* the bytes themselves, 0 if they are not RAM */
int emu_ppm(M *m, const char *file); const uint16_t *emu_screen(const M *m);
void emu_stats(M *m, FILE *o); void emu_profile(M *m, FILE *o, int n);
#ifdef __cplusplus
}
#endif
#endif
