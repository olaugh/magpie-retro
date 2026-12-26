/* shared by video.c and pixels.c only */
#define FM_1 0                  /* one bit a pixel, interleaved lines */
#define FM_2 1                  /* two bits, interleaved */
#define FM_4 2                  /* four planes */
#define FM_8 3                  /* bytes */
#define NINK 48                 /* board 0-15, panel 16-31, panel on a selected line 32-47 */
extern u8 vfmt; extern u16 vpitch, vovf, vback;    /* interleave: a line further is 2000h further, and past vovf vback less */
extern u8 ipat[NINK][4], iidx[32];      /* what each color is in this mode: a pattern, or a number */
extern u16 selx, sely, selr, selb;      /* the last selected line drawn: text on it takes other colors */
/* the bytes of a square, kept (put = 0) or put back (1), 4 a row. Only where lines are interleaved */
void g_cell(u16 x, u16 y, u8 w, u8 h, u8 VDATA *b, u8 put); extern u8 vid_mute; extern u16 vid_epoch; /* counts palettes and modes: what was kept is stale */
#ifdef BIGMODES
u32 vseek(u32 o, u32 *fit);
#endif
