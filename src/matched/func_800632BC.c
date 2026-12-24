#include "common.h"
/* UpdateSpinningRings - spinning rings (track section 19, points in threes): if the racer is near ring i
 * (inside the ring's two radii, close in height), turns the racer around the ring centre by the ring's
 * spin (rotates x/z, adds to the heading) and records the ring in f4E4. The rotation is written inline
 * in the x and z stores, with z stored before the heading - that order is what the original's
 * load/store scheduling needs. */
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; short pad; P3 e[1]; } P3Tbl;
typedef struct { short a, spin; } Ring;
typedef struct {
    int x;              /* 0x000 */
    int y;
    int z;              /* 0x008 */
    short fC;
    u16 angle;          /* 0x00E */
    u8 pad10[0x2EC - 0x10];
    int f2EC;           /* 0x2EC */
    u8 pad2F0[0x4E0 - 0x2F0];
    s8 f4E0;            /* 0x4E0 */
    u8 pad4E1[3];
    s8 ring;            /* 0x4E4 */
} Racer;
extern P3Tbl *gLevelSections[];
extern Ring D_800BC648[];
extern int gTicks;
extern u16 *gCosTable;
extern u16 gSinTable[];
u8 D_800B0B2A;

void UpdateSpinningRings(Racer *r) {
    P3 *p;
    short i;
    int px, pz, y, d;
    int dx, dz, r1, r2;
    int ang, ox;
    short s, c;
    r->ring = -1;
    if (r->f4E0 != 0 && gLevelSections[19] != 0 && gLevelSections[19]->n % 3 == 0 && gLevelSections[19]->n >= 3) {
        p = gLevelSections[19]->e;
        px = r->x >> 10;
        pz = r->z >> 10;
        for (i = 0; i < D_800B0B2A; i++, p += 3) {
            d = (r->f2EC >> 5) - p[0].y;
            if (d < 0)
                d = -d;
            if (d <= 0x100) {
                dx = (p[1].x - p[0].x) >> 5;
                dz = (p[1].z - p[0].z) >> 5;
                r1 = dx * dx + dz * dz;
                dx = (p[2].x - p[0].x) >> 5;
                dz = (p[2].z - p[0].z) >> 5;
                r2 = dx * dx + dz * dz;
                dx = px - (p[0].x >> 5);
                dz = pz - (p[0].z >> 5);
                if (dx * dx + dz * dz >= r1 && dx * dx + dz * dz < r2) {
                    r->ring = i;
                    ang = D_800BC648[i].spin * gTicks;
                    s = (short)gSinTable[ang & 0xFFF] >> 2;
                    c = (short)gCosTable[ang & 0xFFF] >> 2;
                    ox = p[0].x << 5;
                    dx = r->x - ox;
                    dz = r->z - (p[0].z << 5);
                    r->x = ox + ((dx * c + dz * s) >> 12);
                    r->z = (p[0].z << 5) + ((-(dx * s) + dz * c) >> 12);
                    r->angle = (r->angle + ang) & 0xFFF;
                    return;
                }
            }
        }
    }
}
