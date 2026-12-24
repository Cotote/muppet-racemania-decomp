#include "common.h"
extern u16 *D_800B0D20;
extern u16 *D_800B0E2C;
extern short D_800D5A78;
extern short D_800B4998;
extern short D_800B499A;
extern u16 D_800D4C68[];
int D_800B0DF4, D_800B0DA0, D_800B0B64, D_800B0E90, D_800B0DF0, D_800B0C2C;  /* defined in this module ($gp) */
void HeapInit(void) {
    int i;
    D_800B0D20 = D_800D4C68;
    D_800B0E2C = D_800D4C68 + 0x709;
    for (i = 0; i < 0x708; i++) {
        D_800D4C68[i] = (i + 1) * 13;
    }
    D_800D5A78 = 0;
    D_800B4998 = 0;
    D_800B499A = 0x2EE0;
    D_800B0DF4 = 0;
    D_800B0DA0 = 0;
    D_800B0B64 = 0;
    D_800B0E90 = 0;
    D_800B0DF0 = 0;
    D_800B0C2C = 0;
}
