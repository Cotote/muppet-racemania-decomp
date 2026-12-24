#include "common.h"
/* MakeMatrixXY - rotation matrix from an X angle and a Y angle (sin/cos tables, 4096 = 1.0). */
extern short gSinTable[];
extern short *gCosTable;

void MakeMatrixXY(short ax, short ay, MATRIX *m) {
    short sx = gSinTable[ax] >> 2;
    short sy = gSinTable[ay] >> 2;
    short cx = gCosTable[ax] >> 2;
    int cy = gCosTable[ay] >> 2;

    m->m[1][0] = 0;
    m->m[2][0] = -sy;
    m->m[0][0] = cy;
    m->m[0][1] = sx * sy / 4096;
    m->m[1][1] = cx;
    m->m[2][1] = sx * cy / 4096;
    m->m[0][2] = cx * sy / 4096;
    m->m[1][2] = -sx;
    m->m[2][2] = cx * cy / 4096;
}
