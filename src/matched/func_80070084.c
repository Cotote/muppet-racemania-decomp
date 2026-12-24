#include "common.h"
/* GetTrackProgress - finds the level edge-list section (17/18) holding point (x,z); if found, calls
 * GetTrackEdgePoints for it and returns section*128 + D_800B0AE8, else -1. (decl order sets the spill slots) */
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; short pad; P3 e[1]; } P3Tbl;
typedef struct { int vx, vy, vz, pad; } VECTOR;
extern P3Tbl *gLevelSections[];
short D_800B0CC8;
short D_800B0AE8;

extern int IsLeftOfLine(int, int, int, int, int, int);
extern void GetTrackEdgePoints(int, int, int, VECTOR *, VECTOR *);

static inline int PointInQuad(int x, int z, P3 *a, P3 *b, P3 *c, P3 *d) {
    if (IsLeftOfLine(x, z, a->x >> 4, a->z >> 4, b->x >> 4, b->z >> 4) &&
        IsLeftOfLine(x, z, b->x >> 4, b->z >> 4, c->x >> 4, c->z >> 4) &&
        IsLeftOfLine(x, z, c->x >> 4, c->z >> 4, d->x >> 4, d->z >> 4) &&
        IsLeftOfLine(x, z, d->x >> 4, d->z >> 4, a->x >> 4, a->z >> 4))
        return 1;
    return 0;
}

int GetTrackProgress(int x, int z) {
    int ret;
    P3 *a, *b, *c, *d;
    short i;
    VECTOR v;
    ret = -1;
    if (D_800B0CC8 != 0) {
        a = gLevelSections[17]->e;
        b = gLevelSections[18]->e;
        c = &gLevelSections[18]->e[1];
        d = &gLevelSections[17]->e[1];
        for (i = 0; i < D_800B0CC8; i++) {
            if (PointInQuad(x >> 4, z >> 4, a, b, c, d)) {
                GetTrackEdgePoints(x, z, i, &v, &v);
                ret = (i << 7) + D_800B0AE8;
                break;
            }
            a++; b++; c++; d++;
        }
    }
    return ret;
}
