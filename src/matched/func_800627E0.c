#include "names.h"
typedef struct { int x, y, z; } Vec3;
typedef struct { int count; Vec3 pts[1]; } PointList;
typedef struct {
    int x, y, z;
    char pad0C[0x2F4 - 0x0C];
    int vx, vy, vz;
    char pad300[0x442 - 0x300];
    short f442;
    char pad444[0x4EE - 0x444];
    signed char f4EE;
} Car;
extern int gTicks;
extern signed char D_800B0B98;
extern signed char D_800B0EBC;
extern PointList *D_800D1C78;

void HoldRacerAtPoint(Car *car) {
    Vec3 *p;
    short n;

    if (D_800B0EBC != 0 && D_800B0B98 != 0) {
        n = gTicks;
        p = &D_800D1C78->pts[D_800B0EBC + car->f4EE];
        do {
            car->x += ((p->x << 5) - car->x) / 16;
            car->y += ((p->y << 5) - car->y) / 16;
            car->z += ((p->z << 5) - car->z) / 16;
        } while (--n > 0);
        car->vx = 0;
        car->vy = 0;
        car->vz = 0;
        car->f442 -= gTicks << 6;
        if (car->f442 < 0) {
            car->f442 = 0;
        }
    }
}
