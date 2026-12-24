#include "common.h"
/* SamplePath - samples a looping point path: maps the 15-bit phase `t` onto the node range
 * [from, to] (the whole path when they are equal; one extra segment when `wrap`) and writes the
 * point linearly interpolated between the two nearest nodes (in 1/64 steps) to `out`, scaled by 32. */
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; u16 m; P3 e[1]; } P3Tbl;
typedef struct { int vx, vy, vz, pad; } VECTOR;

void SamplePath(P3Tbl *tbl, short from, short to, int t, VECTOR *out, short wrap) {
    int tmp;
    int len, pos, frac;
    int dx, dy, dz;
    short i, j;
    P3 *p, *q;
    out->vx = 0;
    out->vy = 0;
    out->vz = 0;
    if (tbl == 0 || tbl->m == 0)
        return;
    if (from < 0)
        from = 0;
    if (to >= tbl->n)
        to = tbl->n - 1;
    if (from > to) {
        tmp = from;
        from = to;
        to = tmp;
    }
    t &= 0x7FFF;
    if (from == to) {
        len = tbl->n << 6;
        from = 0;
        to = tbl->n - 1;
    } else {
        if (wrap)
            len = (to - from + 1) << 6;
        else
            len = (to - from) << 6;
    }
    pos = t * len / 0x8000;
    i = from + pos / 64;
    j = i + 1;
    frac = pos & 0x3F;
    if (j == to + 1)
        j = from;
    p = &tbl->e[i];
    q = &tbl->e[j];
    dx = (q->x - p->x) * frac;
    dy = (q->y - p->y) * frac;
    dz = (q->z - p->z) * frac;
    out->vx = (p->x << 5) + (dx >> 1);
    out->vy = (p->y << 5) + (dy >> 1);
    out->vz = (p->z << 5) + (dz >> 1);
}
