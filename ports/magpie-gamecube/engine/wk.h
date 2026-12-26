/* The grades of host/mkwk.c. S: the size of a third, the file's first word. A cell: the j-th 19 bits of the word's hash, spread over the j-th third */
#ifndef WK_H
#define WK_H
#define WK_CELL(k, j, S) ((u32)(((unsigned long long)((u32)(k) << 13) * (S)) >> 32) + (j) * (S))
#endif
