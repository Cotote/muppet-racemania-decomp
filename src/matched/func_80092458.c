#include "common.h"
/* RelocateSoundBank - relocates a loaded sound bank (offsets -> pointers) and, if asked, sets up the first
 * sequence: header size, note table pointers, and registers every -2 marker in D_800D3DD0. */
typedef struct { short hdr; short pad[4]; u16 count; } Seq;
typedef struct { short f0; short n; u16 base; short pad; int offs[1]; } Bank;
short *D_800B0A78;
short D_800B0AB2;
short *D_800B0C08;
short D_800B0EC6;
extern short D_800B0AFC;
extern short D_800D3DD0[];

void RelocateSoundBank(Bank *b, u8 flag) {
    short i;
    Seq *first;
    short *p;
    first = 0;
    for (i = 0; i < b->n; i++) {
        if (b->offs[i] != 0) {
            b->offs[i] += (int)b;
            if (first == 0)
                first = (Seq *)b->offs[i];
        }
    }
    if (first != 0 && flag) {
        if (first->hdr < 0) {
            D_800B0AB2 = -first->hdr;
            D_800B0EC6 = 1;
        } else {
            D_800B0AB2 = 12;
            D_800B0EC6 = 0;
        }
        p = (short *)((char *)first + D_800B0AB2);
        D_800B0C08 = p;
        D_800B0A78 = p + first->count;
        for (i = 0; i < first->count; i++) {
            if (p[i] == -2)
                D_800D3DD0[D_800B0AFC++] = i + b->base;
        }
    }
}
