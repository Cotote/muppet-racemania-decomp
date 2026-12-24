#include "names.h"
typedef struct { char data[0x504]; } Car;
void DrawRacerModel(Car *, int);
void DrawRacerBody(Car *, int);
extern signed char D_800B07CB;
extern signed char D_800B0DCE[];
extern signed char D_800B0F19;
extern Car gRacers[];

void DrawMenuRacers(void) {
    Car *c = gRacers;
    short i;

    for (i = 0; i < D_800B0F19; i++, c++) {
        if (D_800B07CB == 0 || D_800B0DCE[i] == 0) {
            DrawRacerModel(c, 0);
            DrawRacerBody(c, 0);
        }
    }
}
