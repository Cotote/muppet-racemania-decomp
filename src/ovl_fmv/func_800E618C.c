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

/* takes a piece from a pool, starting a new page when the old one is full */
void *PoolAlloc(POOL *p, int size) {
    void **page;
    char *r;

    size = (size + 3) & ~3;
    if (p->left < size + 4) {
        page = (void **)p->page;
        *page = p->chain;
        p->chain = page;
        p->pos = p->page = DAlloc(p->heap, p->pageSize);
        if (p->page == 0) {
            p->left = 0;
            return 0;
        }
        p->left = p->pageSize;
    }
    r = p->pos;
    p->pos = r + size;
    p->left -= size;
    return r;
}
