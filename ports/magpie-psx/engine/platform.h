/* What the shared engine needs to know of the PlayStation version: the word graph of host/mkgraph.cpp (words.h) and its own search (search.h). The same on the Mac, where the tests are built */
#ifndef PSX_PLATFORM_H
#define PSX_PLATFORM_H
typedef u32 addr;
extern u8 *lexmem, *lvsmem, *wkmem; extern u8 lexcsw;           /* the graph, the leaves, how well known the words are (0: not in memory); 1: CSW24, which has its own tables for the end of the bag and for the rated players */
#define LEAF(i) (((const s16 *)lvsmem)[i])
#endif
