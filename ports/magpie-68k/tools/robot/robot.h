/* The robot: a script of keys, mouse moves, waits, pictures and measurements, driven once a frame by an emulator without a window. TOOLS.md has the script's words. */
#ifndef ROBOT_H
#define ROBOT_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* what each emulator supplies (hatari.patch, vamiga.cpp) */
int rh_read(uint32_t a);                /* a byte of memory without side effects; -1 where there is none */
void rh_write(uint32_t a, uint8_t v);
void rh_key(int code, int down);        /* the machine's own scan code */
void rh_mouse(int dx, int dy);
void rh_button(int right, int down);
void rh_shot(const char *path);
int64_t rh_clock(void);                 /* CPU clocks since the start */
double rh_hz(void);
void rh_quit(int code);
extern const int rh_amiga;
extern const uint32_t rh_ram[][2];      /* where RAM may be: from, to; ends with 0, 0 */
/* what the emulator calls */
int robot_load(const char *script);     /* 0 if the script is good */
void robot_frame(void);
void robot_step(uint32_t pc);           /* before each instruction, while robot_stepping */
extern int robot_stepping;
int robot_png(const char *path, int w, int h, const uint8_t *rgb);
#ifdef __cplusplus
}
#endif
#endif
