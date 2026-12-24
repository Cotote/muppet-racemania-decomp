/* verify-rodata: 0x800E42AC */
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
int printf(char *, ...);

/* DFree: gives memory back */
void DFree(HEAP *h, void *p) {
    BLOCK *b;
    short n;

    if (p == 0)
        return;
    b = (BLOCK *)((char *)p - 16);
    if (b->magic != BLOCK_USED) {
        printf("Malloc.c:DFree(): Block header not valid!\n");
        return;
    }
    n = DLog2(b->size);
    b->prevFree = 0;
    b->nextFree = h->list[n];
    if (b->nextFree != 0 && b->nextFree->magic != BLOCK_FREE)
        printf("Malloc.c:DFree(): Free block list not valid!");
    h->list[n] = b;
    if (b->nextFree != 0)
        b->nextFree->prevFree = b;
    h->avail += b->size;
    b->magic = BLOCK_FREE;
    DCoalesce(h, b);
}
