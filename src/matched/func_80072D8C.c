#include "names.h"
typedef struct { char data[0x504]; } Car;
void UseOwnVehicle(short, int);
void InitRacer(Car *, int, int, int, int);
extern signed char D_800AC6A4[];
extern signed char D_800AC6C0[];
extern signed char D_800B0794[];
extern signed char D_800B079C[];
extern unsigned char D_800B07A4[];
extern unsigned char D_800B07A8[];
extern unsigned short gModeFlags;
extern signed char D_800B0DCE[];
extern unsigned char gMenuCursor[][2];
extern Car gRacers[];

void InitPlayerSelect(void) {
    short i;

    for (i = 0; i < 2; i++) {
        D_800B079C[i] = 1;
        D_800B0DCE[i] = 0;
        D_800B0794[i] = 0;
        gMenuCursor[i][0] = D_800B07A4[i];
        gMenuCursor[i][1] = D_800B07A8[i];
        UseOwnVehicle(i, 1);
        InitRacer(&gRacers[i], D_800AC6A4[D_800B07A4[i]],
                      (gModeFlags & 0x80) ? 8 : D_800AC6C0[D_800B07A8[i]], 0, 0);
    }
}
