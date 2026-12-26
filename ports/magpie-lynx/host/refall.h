#ifndef REFALL_H
#define REFALL_H
typedef struct { short eq, score; unsigned char sq, dir, len, n, t[16]; } RefPlay;
void ref_open(const char *d68f, const char *lv4, const char *wk); unsigned ref_node(unsigned a, unsigned char *l, unsigned char *acc, unsigned char *end, unsigned *ch); void ref_board(const unsigned char *l);
void ref_find(const unsigned char *rack, const unsigned char *other, unsigned char bag, unsigned char want_, unsigned char few, unsigned char level, unsigned short sd); int ref_n(void); const RefPlay *ref_top(int i); short ref_leave(const RefPlay *p); unsigned ref_cross(int d, int i);
unsigned char ref_check(const unsigned char *sq, const unsigned char *tile, unsigned char n, RefPlay *p); unsigned char ref_word(const unsigned char *w, unsigned char n); unsigned ref_allowed(void);
#endif
