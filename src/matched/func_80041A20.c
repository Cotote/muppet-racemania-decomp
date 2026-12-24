#include "common.h"
/* PickAiTargets - per-racer AI target pick: nearest of the path node ahead (gLevelSections[9]) and, in mode
 * 0x40, the global point gChicken; stores the best squared distance and target in the racer.
 * Note: the try code is a plain block (macro) on the function's own px/py/pz/dx/dy/dz/d, not an inline. */
typedef struct { int x, y, z; } P3;
typedef struct { int n; P3 e[1]; } P3Tbl;
typedef struct {
    int x, y, z;            /* 0x000 */
    u8 pad0C[0x2C0 - 0xC];
    int tx, ty, tz;         /* 0x2C0 */
    int best;               /* 0x2CC */
    u8 pad2D0[0x300 - 0x2D0];
    int hx, hy, hz;         /* 0x300 */
    u8 pad30C[0x354 - 0x30C];
    int flags;              /* 0x354 */
    u8 pad358[0x4D6 - 0x358];
    s8 f4D6;
    s8 f4D7;
    u8 pad4D8[0x4F0 - 0x4D8];
    s8 f4F0;
    u8 pad4F1[0x504 - 0x4F1];
} Racer;
extern Racer gRacers[];
extern short gNumRacers, gNumExtraRacers, gNumCameras;
extern int gRaceTime;
extern u16 gModeFlags;
extern int gChicken, D_800CB65C, D_800CB660;
extern P3Tbl *gLevelSections[];
extern short FindNearestNode(int, int, int, P3Tbl *, int, int, int);

#define TRY() {                     \
    dx = (px >> 5) - x;                       \
    dy = (py >> 5) - y;                       \
    dz = (pz >> 5) - z;                       \
    d = dx * dx + dy * dy + dz * dz;          \
    if (d < r->best) {                        \
        r->best = d;                          \
        r->tx = px;                           \
        r->ty = py;                           \
        r->tz = pz;                           \
    }                                         \
}

void PickAiTargets(void) {
    Racer *r;
    short i;
    int x, y, z;
    short k;
    int px, py, pz, dx, dy, dz, d;
    r = gRacers;
    for (i = 0; i < gNumRacers + gNumExtraRacers; i++, r++) {
        if (r->f4D6 != 0)
            continue;
        if (r->flags & 0x20000) {
            r->best = 0;
            r->tx = r->hx >> 5;
            r->ty = r->hy >> 5;
            r->tz = r->hz >> 5;
            continue;
        }
        x = r->x >> 10;
        y = r->y >> 10;
        z = r->z >> 10;
        if (gRaceTime == 0)
            continue;
        if (r->f4D7 >= gNumCameras || r->f4F0 != 1)
            continue;
        if (gLevelSections[9] != 0) {
            k = FindNearestNode(r->x >> 5, r->y >> 5, r->z >> 5, gLevelSections[9], r->f4F0, 0, 0);
            if (k != -1) {
                px = gLevelSections[9]->e[k].x;
                py = gLevelSections[9]->e[k].y;
                pz = gLevelSections[9]->e[k].z;
                TRY();
            }
        }
        if (gModeFlags & 0x40)
            {
            px = gChicken >> 5;
            py = D_800CB65C >> 5;
            pz = D_800CB660 >> 5;
            TRY();
        }
    }
}
