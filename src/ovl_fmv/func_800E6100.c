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
typedef struct {
    HEAP *heap;
    void *chain; /* full pages, linked through their first word */
    char *page;
    char *pos; /* next free byte */
    u32 left;
    int pageSize;
} POOL;

/* makes a pool that hands out many small pieces quickly */
POOL *PoolCreate(HEAP *h, int size) {
    POOL *p;

    p = DAlloc(h, sizeof(POOL));
    if (p == 0)
        return 0;
    p->page = DAlloc(h, size);
    if (p->page == 0) {
        DFree(h, p);
        return 0;
    }
    p->heap = h;
    p->chain = 0;
    p->left = size;
    p->pageSize = size;
    p->pos = p->page;
    return p;
}
