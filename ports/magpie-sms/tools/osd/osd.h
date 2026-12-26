/* gxtest's osd.h, but files are really read */
#ifndef MY_OSD_H
#define MY_OSD_H
#define load_archive no_archive
#include "../../../gxtest/src/osd.h"
#undef load_archive
int load_archive(char *f, unsigned char *b, int max, char *ext);
#endif
