#include "common.h"
/* FindTrackSegment - which section of the level edge lists (17/18) contains point (x,z); 0 if none.
 * Uses an inline copy of PointInQuad (point-in-quad). */
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; short pad; P3 e[1]; } P3Tbl;
extern P3Tbl *gLevelSections[];

extern int IsLeftOfLine(int, int, int, int, int, int);

static inline int PointInQuad(int x, int z, P3 *a, P3 *b, P3 *c, P3 *d) {
    if (IsLeftOfLine(x, z, a->x >> 4, a->z >> 4, b->x >> 4, b->z >> 4) &&
        IsLeftOfLine(x, z, b->x >> 4, b->z >> 4, c->x >> 4, c->z >> 4) &&
        IsLeftOfLine(x, z, c->x >> 4, c->z >> 4, d->x >> 4, d->z >> 4) &&
        IsLeftOfLine(x, z, d->x >> 4, d->z >> 4, a->x >> 4, a->z >> 4))
        return 1;
    return 0;
}

short FindTrackSegment(int x, int z) {
    P3 *a, *b, *c, *d;
    int i;
    if (gLevelSections[17] != 0 && gLevelSections[18] != 0) {
        if (gLevelSections[17]->n != gLevelSections[18]->n)
            return 0;
        a = gLevelSections[17]->e;
        b = gLevelSections[18]->e;
        c = &gLevelSections[18]->e[1];
        d = &gLevelSections[17]->e[1];
        x >>= 4;
        z >>= 4;
        for (i = 0; i <= gLevelSections[17]->n - 2; i++) {
            if (PointInQuad(x, z, a, b, c, d))
                return i;
            a++; b++; c++; d++;
        }
    }
    return 0;
}
