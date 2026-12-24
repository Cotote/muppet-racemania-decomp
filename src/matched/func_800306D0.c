#include "names.h"
typedef struct { char pad[2]; char f2; char pad3[0x2D]; } Obj30;
typedef struct { char pad[0x4DD]; char f4DD; char pad4DE[0x504 - 0x4DE]; } Car;
extern short gNumExtraRacers;
extern signed char D_800B0DCD;
extern short gNumRacers;
extern Car gRacers[];
extern Obj30 D_800C8B60[];

void ClearRacerDecals(void) {
    short i;

    for (i = 0; i < 6; i++) {
        D_800C8B60[i].f2 = 0;
    }
    for (i = 198; i < 230; i++) {
        D_800C8B60[i].f2 = 0;
    }
    D_800B0DCD = 0;
    for (i = 0; i < gNumRacers + gNumExtraRacers; i++) {
        gRacers[i].f4DD = 0;
    }
}
