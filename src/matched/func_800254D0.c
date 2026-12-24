#include "common.h"
void ScaleMatrix(MATRIX *m, short sx, short sy, short sz) {
    m->m[0][0] = m->m[0][0] * sx / 4096;
    m->m[0][1] = m->m[0][1] * sx / 4096;
    m->m[0][2] = m->m[0][2] * sx / 4096;
    m->m[1][0] = m->m[1][0] * sy / 4096;
    m->m[1][1] = m->m[1][1] * sy / 4096;
    m->m[1][2] = m->m[1][2] * sy / 4096;
    m->m[2][0] = m->m[2][0] * sz / 4096;
    m->m[2][1] = m->m[2][1] * sz / 4096;
    m->m[2][2] = m->m[2][2] * sz / 4096;
}

void MulMatrixRows(MATRIX *m, short sx, short sy, short sz) {
    m->m[0][0] *= sx;
    m->m[0][1] *= sx;
    m->m[0][2] *= sx;
    m->m[1][0] *= sy;
    m->m[1][1] *= sy;
    m->m[1][2] *= sy;
    m->m[2][0] *= sz;
    m->m[2][1] *= sz;
    m->m[2][2] *= sz;
}
