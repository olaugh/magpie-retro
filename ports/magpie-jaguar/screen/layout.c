/* Where things go: one line, of the kind magpie-dos/screen/layout.c has for each of the PC's modes. The numbers are its CGA 320x200's, but for the squares, 14 high, and the consoles' larger rack */
#include "vid.h"
extern const Font f_rackjag;
const Layout layouts[NMODES] = {
/*           size      board  pitch   tile    letter      points  rack       pitch  tile  letter      points  panel          text                          fonts */
 {"JAGUAR",  320, 240, 10, 8, 14, 14, 13, 13, 2, 2, 4, 3, 1, 1,   10, 220, 22, 21, 18, 2, 2, 4, 2, 1, 1,   220, 100, 201, 5, 8, 9, 11, 14, 4, 19, 16,
  &f_text320, &f_tile320, &f_pts320, &f_rackjag, &f_pts320, &f_crd320, &f_wide320, &f_pair320, &f_bold320, &f_text320, 0},
};
