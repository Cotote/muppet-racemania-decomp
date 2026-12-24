#include "common.h"
/* MakeMatrixYZX - rotation matrix from X/Y/Z angles: identity, rotated about Y, then Z, then X; writes the transpose.
 * The math is plain; the statement order and temp sharing were found by tools/mtxsearch.py. */
extern short gSinTable[];
extern short *gCosTable;
void MakeMatrixYZX(short ax, short ay, short az, MATRIX *out) {
    MATRIX m;
    int sx, cx, sy, cy, sz, cz;
    int t1, t2, t3, t4, t5, t7, t8, t9, t10, t11;

    sx = gSinTable[ax] >> 2;
    cx = gCosTable[ax] >> 2;
    sy = gSinTable[ay] >> 2;
    cy = gCosTable[ay] >> 2;
    sz = gSinTable[az] >> 2;
    cz = gCosTable[az] >> 2;
    m.m[0][0] = 4096;
    m.m[0][1] = 0;
    m.m[0][2] = 0;
    m.m[1][0] = 0;
    m.m[1][1] = 4096;
    m.m[1][2] = 0;
    m.m[2][0] = 0;
    m.m[2][1] = 0;
    m.m[2][2] = 4096;
    t10 = -(m.m[0][0] * sy) + m.m[0][2] * cy;
    t9 = -(m.m[2][0] * sy) + m.m[2][2] * cy;
    t4 = m.m[2][0] * cy + m.m[2][2] * sy;
    t11 = -(m.m[1][0] * sy) + m.m[1][2] * cy;
    m.m[0][0] = (m.m[0][0] * cy + m.m[0][2] * sy) / 4096;
    m.m[0][2] = t10 / 4096;
    m.m[1][0] = (m.m[1][0] * cy + m.m[1][2] * sy) / 4096;
    m.m[1][2] = t11 / 4096;
    m.m[2][0] = t4 / 4096;
    m.m[2][2] = t9 / 4096;
    t7 = m.m[1][0] * cz - m.m[1][1] * sz;
    t1 = m.m[0][0] * cz - m.m[0][1] * sz;
    t4 = m.m[2][0] * cz - m.m[2][1] * sz;
    t2 = m.m[1][0] * sz + m.m[1][1] * cz;
    t8 = m.m[0][0] * sz + m.m[0][1] * cz;
    t5 = m.m[2][0] * sz + m.m[2][1] * cz;
    m.m[0][0] = t1 / 4096;
    m.m[0][1] = t8 / 4096;
    m.m[1][0] = t7 / 4096;
    m.m[1][1] = t2 / 4096;
    m.m[2][0] = t4 / 4096;
    m.m[2][1] = t5 / 4096;
    t2 = m.m[1][1] * cx - m.m[1][2] * sx;
    t3 = m.m[1][1] * sx + m.m[1][2] * cx;
    t8 = m.m[0][1] * cx - m.m[0][2] * sx;
    t10 = m.m[0][1] * sx + m.m[0][2] * cx;
    t5 = m.m[2][1] * cx - m.m[2][2] * sx;
    t9 = m.m[2][1] * sx + m.m[2][2] * cx;
    m.m[0][1] = t8 / 4096;
    m.m[0][2] = t10 / 4096;
    m.m[1][1] = t2 / 4096;
    m.m[1][2] = t3 / 4096;
    m.m[2][1] = t5 / 4096;
    m.m[2][2] = t9 / 4096;
    out->m[0][0] = m.m[0][0];
    out->m[0][1] = m.m[1][0];
    out->m[0][2] = m.m[2][0];
    out->m[1][0] = m.m[0][1];
    out->m[1][1] = m.m[1][1];
    out->m[1][2] = m.m[2][1];
    out->m[2][0] = m.m[0][2];
    out->m[2][1] = m.m[1][2];
    out->m[2][2] = m.m[2][2];
}
