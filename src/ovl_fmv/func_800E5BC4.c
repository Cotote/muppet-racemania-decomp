/* verify-rodata: 0x800E41C4 */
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

/* DCoalesce: joins a free block with its free neighbours */
void DCoalesce(HEAP *h, BLOCK *b) {
    BLOCK *prev, *next;

    if (DInvalid(b)) {
        DError("Malloc.c:DCoalesce: Free block is not valid", 0);
        return;
    }
    prev = b->prev;
    next = b->next;
    if (prev != 0 && DInvalid(prev)) {
        DError("Malloc.c:DCoalesce: Previous free block is not valid", 0);
        return;
    }
    if (next != 0 && DInvalid(next)) {
        DError("Malloc.c:DCoalesce: Next free block is not valid", 0);
        return;
    }
    if (prev != 0 && prev->magic == BLOCK_FREE && next != 0 && next->magic == BLOCK_FREE) {
        DUnlink(h, prev);
        DUnlink(h, b);
        DUnlink(h, next);
        DJoin(prev, b);
        DJoin(prev, next);
        DLink(h, prev);
        h->avail += 32;
    } else if (prev != 0 && prev->magic == BLOCK_FREE) {
        DUnlink(h, prev);
        DUnlink(h, b);
        DJoin(prev, b);
        DLink(h, prev);
        h->avail += 16;
    } else if (next != 0 && next->magic == BLOCK_FREE) {
        DUnlink(h, b);
        DUnlink(h, next);
        DJoin(b, next);
        DLink(h, b);
        h->avail += 16;
    }
}
