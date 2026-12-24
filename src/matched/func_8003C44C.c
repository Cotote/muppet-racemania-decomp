#include "names.h"
/* DirFromAngles - direction vector from yaw and pitch angles (x from sin pitch, y/z from cos pitch). */
typedef struct { short vx, vy, vz; } SVec;
extern short gSinTable[];
extern short *gCosTable;

void DirFromAngles(short yaw, short pitch, SVec *v) {
    short c;
    v->vx = -gSinTable[pitch] >> 2;
    c = gCosTable[pitch];
    v->vy = -(c * gCosTable[yaw]) >> 16;
    v->vz = (c * gSinTable[yaw]) >> 16;
}
