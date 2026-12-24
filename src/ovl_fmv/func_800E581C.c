/* verify-rodata: 0x800E3FE8 */
#include "fmv.h"
void DError(char *, int);
short DInvalid(BLOCK *);
short DLog2(int);

/* DJoin: merges two neighbouring blocks */
void DJoin(BLOCK *a, BLOCK *b) {
    if (DInvalid(a)) {
        DError("Malloc.c:DJoin: Block one is not valid", 0);
        return;
    }
    if (DInvalid(b)) {
        DError("Malloc.c:DJoin: Block two is not valid", 0);
        return;
    }
    if (a->next != b) {
        DError("Malloc.c:DJoin: Blocks are not consecutive", 0);
        return;
    }
    a->next = b->next;
    if (a->next != 0) {
        if (DInvalid(a->next)) {
            DError("Malloc.c:DJoin: Next block is not valid", 0);
            return;
        }
        a->next->prev = a;
    }
    a->size += b->size + 16;
}
