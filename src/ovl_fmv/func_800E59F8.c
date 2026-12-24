/* verify-rodata: 0x800E40E4 */
#include "fmv.h"
void DError(char *, int);
short DInvalid(BLOCK *);
short DLog2(int);

/* DLink: puts a block at the front of its free list */
void DLink(HEAP *h, BLOCK *b) {
    short n;

    if (DInvalid(b)) {
        DError("Malloc.c:DLink: Free block is not valid", 0);
        return;
    }
    n = DLog2(b->size);
    b->prevFree = 0;
    b->nextFree = h->list[n];
    h->list[n] = b;
    if (b->nextFree != 0) {
        if (DInvalid(b->nextFree)) {
            DError("Malloc.c:DLink: Next free block is not valid", 0);
            return;
        }
        b->nextFree->prevFree = b;
    }
}
