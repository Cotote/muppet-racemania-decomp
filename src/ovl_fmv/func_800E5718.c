#include "fmv.h"

/* 1 if this can't be a memory block */
short DInvalid2(BLOCK *b) {
    if ((int)b >= 0)
        return 1;
    if ((u32)b > 0x80800000)
        return 1;
    if (b->magic != BLOCK_FREE && b->magic != BLOCK_USED)
        return 1;
    return 0;
}
