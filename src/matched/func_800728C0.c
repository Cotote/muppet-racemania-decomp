#include "common.h"
/* PickRacerTarget - picks what a racer is heading for (f4FE): 0x7F in mode 0x14, else its rival (f4DC), the
 * nearest active item spot (level section 14, +10) closer than the rival, or the track node index from
 * section 9 (+30). Note: the call result reuses the loop counter `i`. */
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; short pad; P3 e[1]; } P3Tbl;
typedef struct { short f; u8 pad[30]; } Slot;
typedef struct {
    int x, y, z;            /* 0x000 */
    u8 pad0C[0x330 - 0xC];
    int f330;               /* 0x330 */
    int pad334;
    int f338;               /* 0x338 */
    int pad33C;
    int f340;               /* 0x340 */
    u8 pad344[0x4DC - 0x344];
    s8 f4DC;                /* 0x4DC */
    u8 pad4DD[0x4FE - 0x4DD];
    s8 f4FE;                /* 0x4FE */
    u8 pad4FF[0x504 - 0x4FF];
} Racer;
extern Racer gRacers[];
extern short gMode, D_800B07E6, gNumRacers;
extern s8 D_800B0EBC, D_800B0B98;
extern u16 D_800C3A42;
extern Slot D_800E2184[];
extern P3Tbl *gLevelSections[];
extern short FindNearestNode(int, int, int, P3Tbl *, int, int, int);

void PickRacerTarget(Racer *r) {
    int best;
    short i;
    int px, py, pz, dx, dy, dz, d;
    s8 cur;
    if (gMode == 0x14) {
        r->f4FE = 0x7F;
        return;
    }
    cur = r->f4DC;
    r->f4FE = cur;
    if (gMode == 1 && cur != -1)
        return;
    if (gMode == 2 || gMode == 7)
        return;
    if (cur != -1) {
        dx = (r->x - gRacers[cur].x) >> 10;
        dy = (r->y - gRacers[cur].y) >> 10;
        dz = (r->z - gRacers[cur].z) >> 10;
        best = dx * dx + dy * dy + dz * dz;
    }
    if (D_800B07E6 != 0) {
        px = r->f330 >> 10;
        py = r->f338 >> 10;
        pz = r->f340 >> 10;
        for (i = 0; i < D_800B0EBC + D_800B0B98 + 1; i++) {
            if (i >= D_800B0EBC && i < D_800B0EBC + D_800B0B98) {
                if (D_800B07E6 == 0 || gNumRacers < 2 || !(D_800C3A42 & 0x40))
                    continue;
            } else if (D_800E2184[i].f != 1) {
                continue;
            }
            dx = px - (gLevelSections[14]->e[i].x >> 5);
            dy = py - (gLevelSections[14]->e[i].y >> 5);
            dz = pz - (gLevelSections[14]->e[i].z >> 5);
            d = dx * dx + dy * dy + dz * dz;
            if (r->f4FE == -1 || d < best) {
                best = d;
                r->f4FE = i + 10;
            }
        }
        if (r->f4FE != -1)
            return;
    }
    if (gLevelSections[9] != 0 && gLevelSections[9]->n < 0x60) {
        i = FindNearestNode(r->f330 >> 5, r->f338 >> 5, r->f340 >> 5, gLevelSections[9], 1, 0, 0);
        if (i != -1)
            r->f4FE = i + 30;
    }
}
