#include "common.h"
extern u16 gSinTable[];
extern u16 *gCosTable;
void MakeMatrixX(short angle, MATRIX *m) {
    short s, c;
    s = (short)gSinTable[angle] >> 2;
    c = (short)gCosTable[angle] >> 2;
    m->m[0][0] = 0x1000;
    m->m[1][0] = 0;
    m->m[2][0] = 0;
    m->m[0][1] = 0;
    m->m[0][2] = 0;
    m->m[2][1] = s;
    m->m[1][2] = -s;
    m->m[1][1] = c;
    m->m[2][2] = c;
}
