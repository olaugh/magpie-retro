/* A copy of tools/draw/layout.c (24 December 2026): the ST only, fonts for small blanks and labels, a line less of panel at 60 Hz in 320x200.
   Where things go on each screen. A square looks square when sw / sh = 1 / A, A the shape of a pixel (mkfonts.py). */
#include "draw.h"
#define G(z, a, b, c, d, e) &a, &b, &c, &d, &e, &z
#define M640 F_(f_crd640, f_text640, f_tile640, f_pts640, f_rack640, f_pts640), &f_pair640, &f_text640, &f_light640
#define F_ G
const Layout layouts[NLAYOUTS] = {
/*                    size      board    pitch   tile    letter       points  rack       pitch tile   letter         points  panel          text                          fonts */
 {"ST 640x400",   640, 400,  16, 10, 24, 24, 23, 23,  1, 1, 3, 4,  1, 1,   16, 371, 30, 27, 27,  1, 1, 3, 5,   1, 1,  392, 248, 340,  8, 14, 14, 17, 26, 8, 30, 21, G(f_crd8, f_text8x14, f_tilehigh, f_pts5x7v, f_rackhigh, f_pts5x7v), &f_pair8x14, 0, 0, &f_lowhigh, &f_labhigh},
 {"ST 640x200, 50 HZ", 640, 200, 16, 6, 26, 12, 25, 11, 1, 1, 4, 1,  2, 1,  16, 186, 32, 28, 12,  1, 1, 4, 1,   2, 1,  416, 224, 168,  8, 8,  8, 10, 14, 8, 27, 14, M640, &f_low640, &f_lab640},
 {"ST 640x200, 60 HZ", 640, 200, 16, 6, 28, 11, 27, 10, 1, 1, 5, 1,  2, 1,  16, 175, 40, 36, 14,  2, 1, 8, 2,   2, 1,  440, 200, 168,  8, 8,  8, 10, 14, 8, 24, 14, M640, &f_low640, &f_lab640},
 {"ST 320x200, 50 HZ", 320, 200, 10, 6, 13, 12, 12, 11, 1, 1, 3, 1,  1, 1,  10, 186, 16, 14, 12,  1, 1, 2, 1,   1, 1,  208, 112, 168,  5, 8,  8, 10, 14, 4, 21, 14, G(f_crd320, f_text320, f_tile320, f_pts320, f_rack320, f_pts320), &f_pair320, &f_bold320, &f_text320, &f_low320, &f_lab320},
 {"ST 320x200, 60 HZ", 320, 200, 10, 6, 14, 11, 13, 10, 1, 1, 3, 1,  1, 1,  10, 175, 20, 18, 14,  1, 1, 4, 2,   1, 1,  222,  98, 160,  5, 8,  8, 10, 14, 4, 18, 14, G(f_crd320, f_text320, f_tile320, f_pts320, f_rack320, f_pts320), &f_pair320, &f_bold320, &f_text320, &f_low320, &f_lab320},
};
