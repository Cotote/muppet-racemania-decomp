#include "common.h"
/* HeapCompact - heap compaction: walks the block list at D_800B4998 (p[0] = used flag, p[1] = size in
 * shorts); merges runs of free blocks until one is >= need (returns it), and slides used blocks down into
 * free space (fixing the owner's back-pointer at block+2). need == 0 compacts one step and returns 0.
 * Notes: switch on (short)state; state 0 sets free = p unconditionally; p and src are reused as temps. */
extern short D_800B4998[];

short *HeapCompact(int need) {
    short *free;
    short *p;
    int state;
    short *src;
    short *dst;
    int n;
    u16 size, fsize;
    free = 0;
    state = 0;
    for (p = D_800B4998; p < &D_800B4998[12000]; p += p[1]) {
        switch ((short)state) {
        case 0:
            free = p;
            if (p[0] == 0)
                state = 1;
            break;
        case 1:
            if (p[0] == 0) {
                free[1] += p[1];
                if (free[1] >= need)
                    return free;
            } else if (p[0] == 1) {
                src = p + 2;
                dst = free + 2;
                size = p[1];
                fsize = free[1];
                free[1] = size;
                for (n = ((short)size >> 1) - 1; n > 0; n--) {
                    *(int *)dst = *(int *)src;
                    src += 2;
                    dst += 2;
                }
                src = *(short **)(free + 2);
                *(short **)src = free + 4;
                free[0] = 1;
                p = free + free[1];
                p[0] = 0;
                p[1] = fsize;
                if (need == 0)
                    return 0;
                state = 0;
                p = free;
            }
            break;
        }
    }
    return 0;
}
