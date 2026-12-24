#include "common.h"
/* HeapAlloc - heap alloc: first free block big enough (size rounded to 2 + 4-short header), else
 * compact via HeapCompact; splits the block, stores the owner handle, zeroes the data and sets
 * *handle (0 on failure). Note: the split address is written as int arithmetic (n*2 + (int)best). */
extern short D_800B4998[];
extern short *HeapCompact(int need);

short *HeapAlloc(int size, short **handle) {
    short *best;
    short *p;
    short n;
    short *q;
    int *d;
    int k;
    p = D_800B4998;
    best = 0;
    n = ((u16)(size + 1) & 0xFFFE) + 4;
    for (; p < &D_800B4998[12000] && best == 0; p += p[1]) {
        if (p[0] == 0 && p[1] >= n && (best == 0 || p[1] < best[1]))
            best = p;
    }
    if (best == 0)
        best = HeapCompact(n);
    if (best != 0) {
        if (best[1] >= n + 4) {
            q = (short *)(n * 2 + (int)best);
            q[1] = best[1] - n;
            q[0] = 0;
            best[1] = n;
        }
        best[0] = 1;
        *(short ***)(best + 2) = handle;
        *handle = best + 4;
        d = (int *)(best + 4);
        for (k = (best[1] - 4) >> 1; k > 0; k--)
            *d++ = 0;
    } else {
        *handle = 0;
    }
    return best;
}
