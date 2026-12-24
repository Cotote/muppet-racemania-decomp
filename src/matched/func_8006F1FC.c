#include "common.h"
/* CheckTrackEdges - checks the two level edge lists (sections 17/18) have the same length and that every
 * step turns the same way (2D cross product > 0); clears the count D_800B0CC8 otherwise.
 * PointInQuad (hidden helper inside it): point (x,z) is inside the quad a-b-c-d (4 side tests via
 * IsLeftOfLine). Tip: `int az = a->z;` fixed the load order (found with the permuter). */
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; short pad; P3 e[1]; } P3Tbl;
extern P3Tbl *gLevelSections[];
short D_800B0CC8;

void CheckTrackEdges(void) {
    P3 *a, *b, *c;
    int i;
    if (gLevelSections[17] != 0 && gLevelSections[18] != 0) {
        if (gLevelSections[17]->n == gLevelSections[18]->n) {
            a = gLevelSections[17]->e;
            b = gLevelSections[18]->e;
            c = &gLevelSections[18]->e[1];
            D_800B0CC8 = gLevelSections[17]->n - 1;
            for (i = 0; i < D_800B0CC8; i++) {
                int az = a->z;
                if ((b->z - az) * (c->x - b->x) - (a->x - b->x) * (b->z - c->z) <= 0)
                    D_800B0CC8 = 0;
                a++; b++; c++;
            }
        }
    }
}

extern int IsLeftOfLine(int, int, int, int, int, int);

int PointInQuad(int x, int z, P3 *a, P3 *b, P3 *c, P3 *d) {
    if (IsLeftOfLine(x, z, a->x >> 4, a->z >> 4, b->x >> 4, b->z >> 4) &&
        IsLeftOfLine(x, z, b->x >> 4, b->z >> 4, c->x >> 4, c->z >> 4) &&
        IsLeftOfLine(x, z, c->x >> 4, c->z >> 4, d->x >> 4, d->z >> 4) &&
        IsLeftOfLine(x, z, d->x >> 4, d->z >> 4, a->x >> 4, a->z >> 4))
        return 1;
    return 0;
}
