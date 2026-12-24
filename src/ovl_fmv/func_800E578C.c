#include "fmv.h"
void DError(char *, int);
short DInvalid(BLOCK *);
short DLog2(int);

/* DInit: sets up a heap with one big free block */
void DInit(HEAP *h, int size) {
    int i;
    BLOCK *b;

    for (i = 0; i < 32; i++)
        h->list[i] = 0;
    size -= sizeof(HEAP) + 16;
    b = (BLOCK *)(h + 1);
    h->list[DLog2(size)] = b;
    b->magic = BLOCK_FREE;
    b->size = size;
    b->prev = 0;
    b->next = 0;
    b->prevFree = 0;
    b->nextFree = 0;
    h->size = size;
    h->avail = size;
}
