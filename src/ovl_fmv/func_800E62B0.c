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

/* empties a pool but keeps its current page */
void PoolReset(POOL *p) {
    void **page, **old;

    page = p->chain;
    while (page != 0) {
        old = page;
        page = *page;
        DFree(p->heap, old);
    }
    p->chain = 0;
    p->pos = p->page;
    p->left = p->pageSize;
}
