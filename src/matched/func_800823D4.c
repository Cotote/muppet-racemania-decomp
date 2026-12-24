#include "common.h"
/* AdjustLevel - raises a level counter by 3 (max 16) when `up` is 1, otherwise lowers it by (up - 1)
 * (min 0). */
extern s8 D_800E039A[];

void AdjustLevel(s8 up) {
    if (up == 1) {
        D_800E039A[0] += 3;
        if (D_800E039A[0] > 16)
            D_800E039A[0] = 16;
    } else {
        D_800E039A[0]++;
        D_800E039A[0] -= up;
        if (D_800E039A[0] < 0)
            D_800E039A[0] = 0;
    }
}
