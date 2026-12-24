#include "names.h"
typedef unsigned short u16;
extern u16 *D_800B0E2C;
extern u16 *D_800B0D20;
extern u16 D_800D5A7A[];
void RestoreFreeSlots(void) {
    while (D_800B0E2C != D_800D5A7A) {
        D_800B0E2C--; D_800B0D20--; *D_800B0D20 = *D_800B0E2C;
    }
}
