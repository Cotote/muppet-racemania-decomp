/* verify-rodata: 0x800E413C */
#include "fmv.h"
void DError(char *, int);
short DInvalid(BLOCK *);
short DLog2(int);

/* DUnlink: takes a block out of its free list */
void DUnlink(HEAP *h, BLOCK *b) {
    if (DInvalid(b)) {
        DError("Malloc.c:DUnlink: Free block is not valid", 0);
        return;
    }
    if (b->prevFree != 0) {
        if (DInvalid(b->prevFree)) {
            DError("Malloc.c:DUnlink: Previous block is not valid", 0);
            return;
        }
        b->prevFree->nextFree = b->nextFree;
    } else {
        h->list[DLog2(b->size)] = b->nextFree;
    }
    if (b->nextFree != 0) {
        if (DInvalid(b->nextFree)) {
            DError("Malloc.c:DUnlink: Next block is not valid", 0);
            return;
        }
        b->nextFree->prevFree = b->prevFree;
    }
}
