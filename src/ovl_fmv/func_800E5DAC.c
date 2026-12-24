/* verify-rodata: 0x800E425C */
#include "fmv.h"
void DError(char *, int);
short DInvalid(BLOCK *);
short DLog2(int);
void DJoin(BLOCK *, BLOCK *);
BLOCK *DSplit(BLOCK *, int);
void DLink(HEAP *, BLOCK *);
void DUnlink(HEAP *, BLOCK *);
void DCoalesce(HEAP *, BLOCK *);
void *DAlloc(HEAP *, int);
void DFree(HEAP *, void *);

/* DAlloc: hands out a piece of memory */
void *DAlloc(HEAP *h, int size) {
    BLOCK *b, *rest;
    short n, k;

    size = (size + 3) & ~3;
    if (size < 16)
        size = 16;
    n = DLog2(size);
    b = 0;
    while (b == 0 && n < 31) {
        b = h->list[n];
        if (b != 0) {
            if (DInvalid(b)) {
                DError("Malloc.c:DAlloc: Heap header corrupted", 0);
                return 0;
            }
            while (b != 0 && b->size < size) {
                b = b->nextFree;
                if (b != 0 && DInvalid(b)) {
                    DError("Malloc.c:DAlloc: Block header corrupted", 0);
                    return 0;
                }
            }
        }
        if (b == 0)
            n++;
    }
    if (b != 0) {
        rest = DSplit(b, size);
        if (rest != 0) {
            b->magic = BLOCK_USED;
            rest->magic = BLOCK_FREE;
            if (b->prevFree != 0)
                b->prevFree->nextFree = b->nextFree;
            else
                h->list[n] = b->nextFree;
            if (b->nextFree != 0)
                b->nextFree->prevFree = b->prevFree;
            k = DLog2(rest->size);
            rest->prevFree = 0;
            rest->nextFree = h->list[k];
            h->list[k] = rest;
            if (rest->nextFree != 0)
                rest->nextFree->prevFree = rest;
            h->avail -= b->size + 16;
            return &b->prevFree;
        } else {
            b->magic = BLOCK_USED;
            if (b->prevFree != 0)
                b->prevFree->nextFree = b->nextFree;
            else
                h->list[n] = b->nextFree;
            if (b->nextFree != 0)
                b->nextFree->prevFree = b->prevFree;
            h->avail -= b->size;
            return &b->prevFree;
        }
    }
    return 0;
}
