/* Where things go on each screen. A square looks square on a 4:3 monitor when sw / sh = 3 w / 4 h; SCREEN.md lists how near each comes. */
#include "vid.h"
#define F(p, w, a, b, c, d, e) &a, &b, &c, &d, &e, &a, &w, &p
#define G(p, w, z, a, b, c, d, e) &a, &b, &c, &d, &e, &z, &w, &p
/* plays by weight (panel.c, by_weight.h): the last three fonts. NOWEIGHTS leaves them out */
#ifndef NOWEIGHTS
#define W0 , 0, 0, 0
#define W2(a, b) , &a, &b, 0
#define W3(a, b, c) , &a, &b, &c
#else
#define W0
#define W2(a, b)
#define W3(a, b, c)
#endif
const Layout layouts[NMODES] = {
#ifdef N64UI                    /* The canvas, not the screen: the board and the flat rack at the left, larger than they are shown, and the panel at the right, dot for dot. t3.c puts them on the television: 0 for 16:9, 1 for 4:3 */
 {"WIDE 16:9", 1004, 768,  26, 21, 45, 45, 44, 44,  1, 4, 6, 8,  3, 3,  26, 704, 62, 58, 59,  1, 5, 7, 10, 4, 4,  712, 292, 294, 10, 18, 17, 23, 26, 7, 28, 18, F(f_pair10, f_wide18, f_text10, f_tile1024, f_pts1024, f_rack1024, f_rpts1024) W2(f_text10, f_light10)},
 {"FULL 4:3",   940, 768,  26, 21, 45, 45, 44, 44,  1, 4, 6, 8,  3, 3,  26, 704, 62, 58, 59,  1, 5, 7, 10, 4, 4,  712, 228, 379,  8, 14, 15, 20, 30, 8, 27, 18, F(f_pair8x14, f_wide14, f_text8x14, f_tilevga, f_pts5x7v, f_rackvga, f_rpts7x10) W2(f_bold8x14, f_text8x14)},
#else
/*              size      board    pitch   tile    letter      points  rack       pitch tile   letter        points  panel          text                          fonts */
 {"CGA 320x200",  320, 200,  10, 6,  14, 12, 13, 11,  1, 1, 3, 1,  1, 1,  10, 187, 18, 16, 13,  1, 1, 3, 1,  1, 1,  220, 100, 168,  5, 8,  9, 11, 14, 4, 19, 12, G(f_pair320, f_wide320, f_crd320, f_text320, f_tile320, f_pts320, f_rack320, f_pts320) W2(f_bold320, f_text320)},
 {"CGA 640x200",  640, 200,  16, 6,  28, 12, 27, 11,  1, 1, 5, 1,  2, 1,  16, 187, 32, 30, 13,  1, 1, 5, 1,  2, 1,  440, 200, 168,  8, 8,  9, 11, 14, 8, 24, 12, G(f_pair640, f_wide640, f_crd640, f_text640, f_tile640, f_pts640, f_rack640, f_pts640) W0},
 {"HERCULES",     720, 348,  16, 12, 32, 20, 31, 19,  1, 2, 5, 3,  2, 1,  16, 314, 56, 48, 32,  1, 3, 7, 5,  2, 2,  504, 216, 296,  8, 12, 13, 16, 24, 8, 26, 16, F(f_pair8x12, f_wide12, f_text8x12, f_tileherc, f_pts5x7, f_rackherc, f_rpts8x9) W0},
 {"EGA 640x350",  640, 350,  16, 12, 28, 20, 27, 19,  1, 2, 4, 3,  2, 1,  16, 314, 48, 44, 33,  1, 3, 7, 5,  2, 2,  440, 200, 298,  8, 12, 13, 16, 24, 8, 24, 16, F(f_pair8x12, f_wide12, f_text8x12, f_tileega, f_pts5x7, f_rackega, f_rpts8x9) W3(f_text8x12, f_light8x12, f_odd8x12)},
 {"VGA 640x480",  640, 480,  16, 14, 28, 28, 27, 27,  1, 2, 4, 5,  2, 2,  16, 437, 40, 38, 39,  1, 3, 5, 7,  2, 2,  440, 200, 416,  8, 14, 15, 20, 30, 8, 24, 21, F(f_pair8x14, f_wide14, f_text8x14, f_tilevga, f_pts5x7v, f_rackvga, f_rpts7x10) W2(f_bold8x14, f_text8x14)},
#ifdef BIGMODES
 {"SVGA 640x480", 640, 480,  18, 13, 28, 28, 27, 27,  1, 2, 4, 5,  2, 2,  18, 437, 40, 38, 39,  1, 3, 5, 7,  2, 2,  440, 200, 416,  8, 14, 15, 20, 30, 8, 24, 21, F(f_pair8x14, f_wide14, f_text8x14, f_tilevga, f_pts5x7v, f_rackvga, f_rpts7x10) W2(f_bold8x14, f_text8x14)},
 {"SVGA 800x600", 800, 600,  22, 17, 35, 35, 34, 34,  1, 3, 5, 6,  2, 2,  22, 548, 50, 47, 48,  1, 4, 6, 8,  3, 3,  552, 248, 520, 10, 18, 19, 25, 38, 6, 24, 20, F(f_pair10, f_wide18, f_text10, f_tile800, f_pts800, f_rack800, f_rpts800) W2(f_text10, f_light10)},
 {"SVGA 1024x768",1024, 768,  26, 21, 45, 45, 44, 44,  1, 4, 6, 8,  3, 3,  26, 704, 62, 58, 59,  1, 5, 7, 10, 4, 4,  712, 312, 664, 12, 22, 24, 31, 48, 9, 25, 20, F(f_pair12, f_wide22, f_text12, f_tile1024, f_pts1024, f_rack1024, f_rpts1024) W3(f_bold12, f_text12, f_odd12)},
#endif
#endif
};
