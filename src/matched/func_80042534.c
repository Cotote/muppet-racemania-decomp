#include "names.h"
/* BuildDepthTables - builds two lookup tables (depth -> scale curves): D_800BA758 (2400 entries) and
 * D_800CB788 (12000 entries, far part taken from the first table), each rising by at most 4 per step.
 * Hidden after it: VSyncHandler (calls FlipIfReady, bumps and returns the counter gVSyncCount) and the
 * empty func_80042754. */
extern short D_800BA758[];
extern short D_800CB788[];
short *D_800B0A9C;
short *D_800B0CA8;
volatile int gVSyncCount;
extern void FlipIfReady(void);

void BuildDepthTables(int n) {
    int i;
    for (i = 0; i < 2400; i++) {
        if (i < 16) {
            D_800BA758[i] = i * 4 + 4000;
        } else {
            D_800BA758[i] = (0x5AA - 0x1DE20 / (i + 0x100)) * 4;
            if (D_800BA758[i] >= 0x1550)
                D_800BA758[i] = 0x1550;
            if (D_800BA758[i - 1] + 4 < D_800BA758[i])
                D_800BA758[i] = D_800BA758[i - 1] + 4;
        }
    }
    for (i = 0; i < 12000; i++) {
        if (i < 48) {
            D_800CB788[i] = i * 4;
        } else if (n * 2 + 0x80 < i) {
            D_800CB788[i] = D_800BA758[i / 32];
        } else {
            D_800CB788[i] = (1000 - 0x88B80 / (i + 0x200)) * 4;
            if (D_800CB788[i] >= 4000)
                D_800CB788[i] = 0xF9C;
            if (D_800CB788[i - 1] + 4 < D_800CB788[i])
                D_800CB788[i] = D_800CB788[i - 1] + 4;
        }
    }
    D_800B0CA8 = D_800CB788;
    D_800B0A9C = D_800BA758;
}

int VSyncHandler(void) {
    FlipIfReady();
    gVSyncCount += 1;
    return gVSyncCount;
}

void func_80042754(void) {
}
