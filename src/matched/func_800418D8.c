#include "names.h"
typedef struct {
    char pad0[0x2CC];
    int best;
    char pad2D0[0x4DC - 0x2D0];
    signed char hit;
    char pad4DD[0x501 - 0x4DD];
    char f501;
    char pad502[2];
} Car;
void CollideRacers(Car *, Car *);
extern short gNumExtraRacers;
extern short gNumRacers;
extern int D_800C3068[];
extern Car gRacers[];

void CollideAllRacers(void) {
    int i, j;

    for (i = 0; i < gNumRacers + gNumExtraRacers; i++) {
        gRacers[i].best = 0x7FFFFFFF;
        gRacers[i].hit = -1;
        gRacers[i].f501 = 0;
        D_800C3068[i] = 0x7FFFFFFF;
    }
    for (i = 1; i < gNumRacers + gNumExtraRacers; i++) {
        for (j = 0; j < i; j++) {
            CollideRacers(&gRacers[j], &gRacers[i]);
        }
    }
}
