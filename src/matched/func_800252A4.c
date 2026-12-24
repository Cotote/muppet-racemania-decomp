#include "common.h"
/* MakeMatrixZY - rotation matrix from a Z angle and a Y angle (sin/cos tables, 4096 = 1.0). */
extern short gSinTable[];
extern short *gCosTable;

void MakeMatrixZY(short az, short ay, MATRIX *m) {
    short cy = gCosTable[ay] >> 2;
    short sz = gSinTable[az] >> 2;
    int cz = gCosTable[az] >> 2;
    short sy = gSinTable[ay] >> 2;

    m->m[0][0] = cz;
    m->m[1][0] = sz * cy / 4096;
    m->m[2][0] = sz * sy / 4096;
    m->m[0][1] = -sz;
    m->m[1][1] = cz * cy / 4096;
    m->m[2][1] = cz * sy / 4096;
    m->m[0][2] = 0;
    m->m[1][2] = -sy;
    m->m[2][2] = cy;
}
