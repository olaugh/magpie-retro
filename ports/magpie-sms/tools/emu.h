/* what run.cpp asks of an emulator: gpgx.c (Genesis Plus GX) and gear.cpp (Gearsystem) */
#ifdef __cplusplus
extern "C" {
#endif
enum { P_U = 1, P_D = 2, P_L = 4, P_R = 8, P_1 = 16, P_2 = 32, P_S = 128 };   /* P_S: START on the Game Gear, Pause on the Master System */
int emu_load(const char *rom, int gg, int pal);
void emu_frame(int draw, int pad);
int emu_read(unsigned a);               /* through the banks as they are now */
void emu_write(unsigned a, int v);      /* work RAM only */
int emu_pic(unsigned char *rgb, int *h);        /* width; rgb: 256 * 240 * 3 at most */
unsigned char *emu_sram(void);          /* 32 KB */
void emu_reset(void);
int emu_pc(void);
extern const char *emu_name;
#ifdef __cplusplus
}
#endif
