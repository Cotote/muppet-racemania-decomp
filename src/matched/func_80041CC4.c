#include "names.h"
typedef struct { char pad0[0x28]; int x, y, z; char pad34[0x64 - 0x34]; short f64; char pad66[0x70 - 0x66]; } View;
typedef struct {
    char pad0[0x2C0];
    int x, y, z, f2CC;
    char pad2D0[0x354 - 0x2D0];
    int flags;
    char pad358[0x4C7 - 0x358];
    unsigned char f4C7;
    char pad4C8[0x4D6 - 0x4C8];
    signed char f4D6;
    char pad4D7[0x4F2 - 0x4D7];
    signed char view;
    char pad4F3[0x504 - 0x4F3];
} Car;
extern short D_800B07F8;
extern int gCountdown;
extern short gNumExtraRacers;
extern short gNumRacers;
extern Car gRacers[];
extern View gCameras[];

void SnapRacersToCameras(void) {

    short i;
    Car *c = gRacers;

    for (i = 0; i < gNumRacers + gNumExtraRacers; i++, c++) {
        if (gCameras[c->view].f64 != -1) {
            if ((c->flags & 0x10000) ||
                (c->f4D6 == 0 && ((c->f4C7 != 0 && !(c->flags & 0x20000)) || gCountdown >= D_800B07F8))) {
                c->f2CC = 0;
                c->x = gCameras[c->view].x >> 5;
                c->y = gCameras[c->view].y >> 5;
                c->z = gCameras[c->view].z >> 5;
            }
        }
    }
}
