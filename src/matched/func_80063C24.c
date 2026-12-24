#include "common.h"
/* UpdateJumpRamps - jump ramps (track section 16, 5 points each): finds the nearest ramp; if the racer is inside
 * its radius, rotates the racer's old/new positions into the ramp frame and, when it crosses the ramp lip,
 * adds a launch impulse to f45E..f462 and records the ramp (f4E3). */
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; u16 pad; P3 pts[1]; } CPList;
typedef struct { short a, b; s8 on; u8 pad[7]; } Ramp;
typedef struct {
    u8 pad000[0x330];
    int x, ox, y, oy, z, oz;    /* 0x330 */
    u8 pad348[0x45E - 0x348];
    short f45E, f460, f462;     /* 0x45E */
    u8 pad464[0x4E3 - 0x464];
    s8 ramp;                    /* 0x4E3 */
} Racer;
s8 D_800B0C58;
extern CPList *gLevelSections[];
extern Ramp D_800D19C4[];
extern short *gCosTable;
extern short gSinTable[];
extern u8 *gRandomBytes;
extern int ratan2(int, int);

void UpdateJumpRamps(Racer *r) {
    int pz;
    int px;
    int big;
    int qx;
    short i;
    int t;
    int qz;
    short a1;
    int best;
    int s;
    int lim;
    int py;
    int dx;
    short a2;
    int qy;
    int u;
    short k;
    int ox;
    int c;
    int dy;
    int v[3][4];
    int dz;
    int d;
    P3 *e;
    int oy;
    int oz;

    r->ramp = -1;
    k = 0;
    if (D_800B0C58 == 0)
        return;
    best = 0x7FFFFFFF;
    px = r->x >> 5;
    py = r->y >> 5;
    pz = r->z >> 5;
    ox = r->ox >> 5;
    oy = r->oy >> 5;
    oz = r->oz >> 5;
    e = gLevelSections[16]->pts;
    qx = r->x >> 10;
    qy = r->y >> 10;
    qz = r->z >> 10;
    for (i = 0; i < D_800B0C58; i++, e += 5) {
        dx = (e->x >> 5) - qx;
        dy = (e->y >> 5) - qy;
        dz = (e->z >> 5) - qz;
        d = dx * dx + dy * dy + dz * dz;
        if (d < best) {
            best = d;
            k = i;
        }
    }
    if (D_800D19C4[k].on == 0)
        return;
    lim = D_800D19C4[k].b;
    if (lim < D_800D19C4[k].a)
        lim = D_800D19C4[k].a;
    lim /= 16;
    if (lim * lim < best)
        return;
    e = &gLevelSections[16]->pts[k * 5];
    v[0][0] = ox - e->x;
    v[1][0] = oy - e->y;
    v[2][0] = oz - e->z;
    v[0][1] = px - e->x;
    v[1][1] = py - e->y;
    v[2][1] = pz - e->z;
    v[0][2] = e[1].x - e->x;
    v[1][2] = e[1].y - e->y;
    v[2][2] = e[1].z - e->z;
    v[1][0] = -v[1][0];
    v[1][1] = -v[1][1];
    v[1][2] = -v[1][2];
    a1 = ratan2(v[2][2], v[1][2]) & 0xFFF;
    c = gCosTable[-a1 & 0xFFF] >> 2;
    s = gSinTable[-a1 & 0xFFF] >> 2;
    py = (v[1][0] * c - v[2][0] * s) / 4096;
    pz = (v[1][0] * s + v[2][0] * c) / 4096;
    v[1][0] = py;
    v[2][0] = pz;
    py = (v[1][1] * c - v[2][1] * s) / 4096;
    pz = (v[1][1] * s + v[2][1] * c) / 4096;
    v[1][1] = py;
    v[2][1] = pz;
    py = (v[1][2] * c - v[2][2] * s) / 4096;
    pz = (v[1][2] * s + v[2][2] * c) / 4096;
    v[1][2] = py;
    v[2][2] = pz;
    a2 = -ratan2(v[0][2], v[1][2]) & 0xFFF;
    s = gSinTable[-a2 & 0xFFF] >> 2;
    c = gCosTable[-a2 & 0xFFF] >> 2;
    px = (v[0][0] * c - v[1][0] * s) / 4096;
    py = (v[0][0] * s + v[1][0] * c) / 4096;
    v[0][0] = px;
    v[1][0] = py;
    px = (v[0][1] * c - v[1][1] * s) / 4096;
    py = (v[0][1] * s + v[1][1] * c) / 4096;
    v[0][1] = px;
    v[1][1] = py;
    px = (v[0][2] * c - v[1][2] * s) / 4096;
    py = (v[0][2] * s + v[1][2] * c) / 4096;
    v[0][2] = px;
    v[1][2] = py;
    if (v[1][1] < -0x40)
        return;
    big = v[1][1] < v[1][0];
    v[1][2] = v[1][2] + v[1][2] * (s8)*gRandomBytes++ / 512;
    if (v[1][2] + 0x40 < v[1][1])
        return;
    best = v[0][1] * v[0][1] + v[2][1] * v[2][1];
    dx = e[2].x - e->x;
    dy = e[2].y - e->y;
    dz = e[2].z - e->z;
    lim = dx * dx + dy * dy + dz * dz;
    if (lim < best)
        return;
    if (v[1][1] < 0)
        v[1][1] = 0;
    py = (v[1][2] - v[1][1]) / 8 + 0x60;
    if (big)
        py *= 2;
        c = gCosTable[a2];
    s = gSinTable[a2];
    t = py * c >> 14;
    px = -(py * s) >> 14;
    py = t;
    c = gCosTable[a1];
    s = gSinTable[a1];
    t = py * c >> 14;
    u = py * s >> 14;
    py = t;
    pz = u;
    r->f45E = r->f45E + px * 3 / 4;
    r->f460 -= py * 3 / 4;
    r->f462 += pz * 3 / 4;
    r->ramp = k / 3;
}
