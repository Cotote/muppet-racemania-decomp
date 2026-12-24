#include "common.h"
/* ResetUnlocks - resets unlock bits / the 9x4 slot flags (sets 0x40); hidden UnlockAllVehicles sets the
 * defaults (calls it, then 0x1FF slots, 4 pairs and one byte). */
typedef struct { int bits[2]; } Unlock;
typedef struct { short f; short pad[3]; } Slot8;
typedef struct { u8 a, b; } Pair;
extern int D_800E02BC;
extern Unlock gVehicleUnlocks[];
extern Slot8 gCourseFlags[][4];
extern Pair D_800E02B0[];
extern u8 D_800E02B9;

void ResetUnlocks(void) {
    short i, j;
    D_800E02BC = -1;
    for (i = 0; i < 25; i++) {
        gVehicleUnlocks[i].bits[0] = -1;
        gVehicleUnlocks[i].bits[1] = -1;
    }
    for (i = 0; i < 9; i++)
        for (j = 0; j < 4; j++)
            gCourseFlags[i][j].f |= 0x40;
}

void UnlockAllVehicles(void) {
    short i, j;
    ResetUnlocks();
    for (i = 0; i < 9; i++)
        for (j = 0; j < 4; j++)
            gCourseFlags[i][j].f = 0x1FF;
    for (i = 0; i < 4; i++) {
        D_800E02B0[i].a = 3;
        D_800E02B0[i].b = 0x24;
    }
    D_800E02B9 = 3;
}
