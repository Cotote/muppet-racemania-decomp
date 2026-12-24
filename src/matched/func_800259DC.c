#include "names.h"
/* HeapStats - sums the used/free sizes of the heap blocks in D_800B4998.
 * The listed size also covers the next, unreferenced-by-symbol function HeapFreeSlots, which frees the
 * texture slots listed in a block (*pp) and clears the pointer. */
void func_80019F6C(int, char *, char *, unsigned short **);
extern char *D_800B0D3C;
extern char *D_800B0D54;
extern unsigned short *D_800B0E2C;
extern short D_800B4998[];

void HeapStats(int *used, int *unused) {
    short *p;

    *used = 0;
    *unused = 0;
    for (p = D_800B4998; p < &D_800B4998[0x2EE0]; p += p[1]) {
        if (p[0] == 0) {
            *unused += p[1];
        } else {
            *used += p[1];
        }
    }
}

/* header in front of every heap block; size counts shorts and includes the header */
typedef struct { short used, size, pad[2]; } HeapBlock;

void HeapFreeSlots(unsigned short **pp) {
    HeapBlock *h;
    unsigned short *p;
    int n;
    short v;

    if (*pp != 0) {
        h = (HeapBlock *)*pp - 1;
        h->used = 0;
        p = (unsigned short *)(h + 1);
        for (n = (h->size - 4) >> 1; n > 0; n--, p += 2) {
            if (*(int *)p & 0x7FFF7FFF) {
                v = p[0] & 0x7FFF;
                if (v != 0) {
                    func_80019F6C(v, D_800B0D3C, D_800B0D54, &D_800B0E2C);
                    *D_800B0E2C++ = v;
                }
                v = p[1] & 0x7FFF;
                if (v != 0) {
                    func_80019F6C(v, D_800B0D3C, D_800B0D54, &D_800B0E2C);
                    *D_800B0E2C++ = v;
                }
            }
        }
        *pp = 0;
    }
}
