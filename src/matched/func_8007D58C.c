#include "common.h"
typedef struct { int vx, vy, vz, pad; } VECTOR;
extern VECTOR gRotated;

void RotateOffset(int x, int y, int z, MATRIX *m) {
    int nx = -x;
    int nz = -z;

    gRotated.vx = (nx * m->m[0][0] + y * m->m[0][1] + nz * m->m[0][2]) >> 7;
    gRotated.vy = (nx * m->m[1][0] + y * m->m[1][1] + nz * m->m[1][2]) >> 7;
    gRotated.vz = (nx * m->m[2][0] + y * m->m[2][1] + nz * m->m[2][2]) >> 7;
}
