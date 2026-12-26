/* The positions of a real game on every screen: ../../../samplepos, as in magpie-dos/test/demo.c */
#define GY u16
#define GROWS const u8
#include "engine.h"
#include "app.h"
#include "big.h"
#include "draw.h"
#ifndef HAVE_ENGINE
const u8 points[27] = {0, 1, 3, 3, 2, 1, 4, 2, 4, 1, 8, 5, 1, 3, 1, 1, 3, 10, 1, 1, 1, 1, 4, 4, 8, 4, 10};
#endif
#include "../../../samplepos/drawpos.h"
