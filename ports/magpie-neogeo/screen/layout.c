/* Where things go: the two boards of tools/mkgfx.py, which draws the empty ones with the panel beside them. 0: squares of 13 pixels and a large rack under the board; 1: squares of 14 and the rack in the panel.
   Nothing that matters is outside the middle 304 columns: many televisions do not show the rest */
#include "vid.h"
static const Font there = {8, 8};      /* the letters are in the sprites (tools/mkgfx.py); asked here is only how far one of 10 to 15 goes, and whether plays can be styled */
const Layout layouts[NMODES] = {
/*              size      board  pitch   tile    (letter, points: in the tiles)  rack        pitch  tile                               panel               text       fonts, of which only that there are bold ones matters here */
 {"RACK LARGE",  320, 224, 16, 8, 13, 13, 12, 12, 0, 0, 0, 0, 0, 0,   16, 205, 21, 20, 17, 0, 0, 0, 0, 0, 0,   212, 100, 185, 5, 8, 9, 11, 14, 4, 19, 16, 0, 0, 0, 0, 0, 0, 0, &there, &there, &there, 0},
 {"BOARD LARGE", 320, 224, 16, 9, 14, 14, 13, 13, 0, 0, 0, 0, 0, 0,  229, 166, 12, 11, 18, 0, 0, 0, 0, 0, 0,   227,  85, 163, 5, 8, 9, 11, 14, 3, 16, 13, 0, 0, 0, 0, 0, 0, 0, &there, &there, &there, 0},
};
