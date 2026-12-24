#include "names.h"
/* Notes: variables are reused like the original (h holds the 2nd-edge x slope, sx/sy the final slope); `xa = xb = p->x << 10`. */
/* GetTriangleHeight - height (y) of a triangle at ground point (x, z): sorts the three corners by z, walks
 * down the two edges from the far corner to the scanline z, then interpolates across in x.
 * Corner coordinates use 10 extra fraction bits; the result drops 5 of them. */
typedef struct { int x, y, z; } V3;

int GetTriangleHeight(int x, int z, V3 *a, V3 *b, V3 *c) {
    V3 *t;
    V3 *p;
    int z0;
    int xa, ya, xb, yb;
    int h;
    int sx, sy;

    if (a->z > b->z) { t = a; a = b; b = t; }
    if (b->z > c->z) { t = b; b = c; c = t; }
    if (a->z > b->z) { t = a; a = b; b = t; }
    if (z < b->z || b->z == c->z) {
        p = a;
        a = b;
        b = c;
    } else {
        p = c;
    }
    z0 = p->z;
    xa = xb = p->x << 10;
    z -= z0;
    ya = p->y << 10;
    yb = ya;
    if (z != 0) {
        h = a->z - z0;
        if (h != 0) {
            sx = ((a->x << 10) - xb) / h;
            sy = ((a->y << 10) - ya) / h;
            xa = xb + sx * z;
            ya += sy * z;
        }
        sx = b->z - z0;
        if (sx != 0) {
            h = ((b->x << 10) - xb) / sx;
            xb += h * z;
            yb += ((b->y << 10) - yb) / sx * z;
        }
    }
    xa >>= 10;
    xb >>= 10;
    if (xa == xb) {
        ya = (ya + yb) / 2;
    } else if (xa < xb) {
        h = x - xa;
        if (h != 0) {
            sx = xb - xa;
            sy = (yb - ya) / sx;
            ya += sy * h;
        }
    } else {
        h = x - xb;
        if (h != 0) {
            sx = xa - xb;
            sy = (ya - yb) / sx;
            yb += sy * h;
        }
        ya = yb;
    }
    return ya >> 5;
}
