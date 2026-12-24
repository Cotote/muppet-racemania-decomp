#include "common.h"
/* UpdateRacerSegment - keeps the racer's track-segment index (f490) up to date: if the racer is no longer inside the
 * current quad between the two track-edge lists, searches up to 5 segments back and forward. */
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; u16 pad; P3 pts[1]; } CPList;
typedef struct {
    int x, y, z;
    u8 pad0C[0x490 - 0xC];
    short seg;              /* 0x490 */
} Racer;
extern CPList *gLevelSections[];
extern int IsLeftOfLine(int, int, int, int, int, int);

static inline int InQuad(int x, int z, P3 *a, P3 *b, P3 *c, P3 *d) {
    if (IsLeftOfLine(x, z, a->x >> 4, a->z >> 4, b->x >> 4, b->z >> 4)
        && IsLeftOfLine(x, z, b->x >> 4, b->z >> 4, c->x >> 4, c->z >> 4)
        && IsLeftOfLine(x, z, c->x >> 4, c->z >> 4, d->x >> 4, d->z >> 4)
        && IsLeftOfLine(x, z, d->x >> 4, d->z >> 4, a->x >> 4, a->z >> 4))
        return 1;
    return 0;
}

void UpdateRacerSegment(Racer *r) {
    int x, z;
    P3 *a, *b, *c, *d;
    int k;
    int lo, hi;

    if (gLevelSections[17] != 0 && gLevelSections[18] != 0 && gLevelSections[17]->n == gLevelSections[18]->n) {
        x = r->x >> 9;
        z = r->z >> 9;
        a = &gLevelSections[17]->pts[r->seg];
        b = &gLevelSections[18]->pts[r->seg];
        c = b + 1;
        d = a + 1;
        if (!InQuad(x, z, a, b, b + 1, a + 1)) {
            lo = r->seg - 1;
            hi = r->seg + 1;
            for (k = 1; k < 6; k++, lo--, hi++) {
                if (lo >= 0 && InQuad(x, z, a - k, b - k, c - k, d - k)) {
                    r->seg -= k;
                    return;
                }
                if (hi <= gLevelSections[17]->n - 2 && InQuad(x, z, a + k, b + k, c + k, d + k)) {
                    r->seg += k;
                    return;
                }
            }
        }
    }
}
