/* verify-rodata: 0x800E408C */
#include "fmv.h"
void DError(char *, int);
short DInvalid(BLOCK *);
short DLog2(int);

/* DSplit: cuts a block down to size and returns the rest as a new block (0 if too small to bother) */
BLOCK *DSplit(BLOCK *b, int size) {
    BLOCK *rest;
    int left;

    if (DInvalid(b)) {
        DError("Malloc.c:DSplit: Free block is not valid", 0);
        return 0;
    }
    left = b->size - size - 16;
    if (left >= 64) {
        rest = (BLOCK *)((char *)b + (size + 16));
        rest->prev = b;
        rest->next = b->next;
        b->next = rest;
        if (rest->next != 0) {
            if (DInvalid(rest->next)) {
                DError("Malloc.c:DSplit: Next block is not valid", 0);
                return 0;
            }
            rest->next->prev = rest;
        }
        b->size = size;
        rest->size = left;
        return rest;
    }
    return 0;
}
