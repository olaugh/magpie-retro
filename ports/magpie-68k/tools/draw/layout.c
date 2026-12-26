/* Where things go on each screen. A square looks square when sw / sh = 1 / A, A the shape of a pixel (mkfonts.py); layoutcheck.py checks every line. */
#include "draw.h"
#define F(a, b, c, d, e) &a, &b, &c, &d, &e, &a
#define G(z, a, b, c, d, e) &a, &b, &c, &d, &e, &z
#if defined(FONTS_ST) || defined(FONTS_ALL)
#define IFST(...) __VA_ARGS__
#else
#define IFST(...) {0}
#endif
#if defined(FONTS_AMIGA) || defined(FONTS_ALL)
#define IFAM(...) __VA_ARGS__
#else
#define IFAM(...) {0}
#endif
#define M640 F_(f_crd640, f_text640, f_tile640, f_pts640, f_rack640, f_pts640), &f_pair640, &f_text640, &f_light640
#define F_ G
const Layout layouts[NLAYOUTS] = {
/*                    size      board    pitch   tile    letter       points  rack       pitch tile   letter         points  panel          text                          fonts */
 IFST({"ST 640x400",   640, 400,  16, 10, 24, 24, 23, 23,  1, 1, 3, 4,  1, 1,   16, 371, 30, 27, 27,  1, 1, 3, 5,   1, 1,  392, 248, 340,  8, 14, 14, 17, 26, 8, 30, 21, G(f_crd8, f_text8x14, f_tilehigh, f_pts5x7v, f_rackhigh, f_pts5x7v), &f_pair8x14, 0, 0}),
 IFST({"ST 640x200, 50 HZ", 640, 200, 16, 6, 26, 12, 25, 11, 1, 1, 4, 1,  2, 1,  16, 186, 32, 28, 12,  1, 1, 4, 1,   2, 1,  416, 224, 168,  8, 8,  8, 10, 14, 8, 27, 14, M640}),
 IFST({"ST 640x200, 60 HZ", 640, 200, 16, 6, 28, 11, 27, 10, 1, 1, 5, 1,  2, 1,  16, 175, 40, 36, 14,  2, 1, 8, 2,   2, 1,  440, 200, 168,  8, 8,  8, 10, 14, 8, 24, 14, M640}),
 IFST({"ST 320x200, 50 HZ", 320, 200, 10, 6, 13, 12, 12, 11, 1, 1, 3, 1,  1, 1,  10, 186, 16, 14, 12,  1, 1, 2, 1,   1, 1,  208, 112, 168,  5, 8,  8, 10, 14, 4, 21, 14, G(f_crd320, f_text320, f_tile320, f_pts320, f_rack320, f_pts320), &f_pair320, &f_bold320, &f_text320}),
 IFST({"ST 320x200, 60 HZ", 320, 200, 10, 6, 14, 11, 13, 10, 1, 1, 3, 1,  1, 1,  10, 175, 20, 18, 14,  1, 1, 4, 2,   1, 1,  222,  98, 168,  5, 8,  8, 10, 14, 4, 18, 14, G(f_crd320, f_text320, f_tile320, f_pts320, f_rack320, f_pts320), &f_pair320, &f_bold320, &f_text320}),
 IFAM({"AMIGA 640x256", 640, 256, 16, 11, 27, 14, 26, 13,  1, 1, 4, 2,  1, 1,   16, 229, 48, 42, 22,  2, 1, 5, 3,   2, 1,  424, 216, 214,  8, 11, 11, 13, 18, 5, 26, 16, F(f_text8x10, f_tilepal, f_pts6x6, f_rackpal, f_rpts8x8), &f_pair8x10, &f_text8x10, &f_light8x11}),
 IFAM({"AMIGA 640x200", 640, 200, 16, 6, 28, 12, 27, 11,  1, 1, 5, 1,  2, 1,   16, 186, 32, 30, 12,  1, 1, 5, 1,   2, 1,  440, 200, 168,  8, 8,  8, 10, 14, 5, 24, 14, M640}),
 IFAM({"AMIGA 640x512", 640, 512, 16, 15, 27, 28, 26, 27,  1, 2, 4, 5,  1, 1,   16, 454, 50, 44, 46,  2, 3, 6, 8,   2, 3,  424, 216, 440,  8, 14, 15, 20, 30, 5, 26, 21, G(f_crd8, f_text8x14, f_tilepalace, f_pts5x7v, f_rackpalace, f_rpts7x10), &f_pair8x14, &f_bold8x14, &f_text8x14}),
 IFAM({"AMIGA 640x400", 640, 400, 16, 10, 28, 24, 27, 23,  1, 1, 4, 4,  1, 1,   16, 371, 36, 32, 27,  1, 1, 4, 5,   1, 1,  440, 200, 340,  8, 14, 14, 17, 26, 5, 24, 21, G(f_crd8, f_text8x14, f_tilentlace, f_pts5x7v, f_rackntlace, f_pts5x7v), &f_pair8x14, &f_bold8x14, &f_text8x14}),
};
