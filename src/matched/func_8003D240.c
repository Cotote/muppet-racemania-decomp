#include "common.h"
/* SlideAlongWall - slides the racer along a wall edge (a->b): checks the move (x0,z0)->(x1,z1) at height y fits
 * between the edge's low/high limits, then rotates the velocity into the edge frame, clamps the push-off,
 * steers the racer (D_800B0B44) and stores the new velocity/position. Returns 1 if it slid. */
typedef struct { int x, z, lo, hi; } Edge;
short D_800B0CE6;
int D_800B0CF0, D_800B0CFC;
short D_800B0DA4, D_800B0F62, D_800B0C30, D_800B0C40;
u16 D_800B0F68;
short D_800B0AC8, D_800B0B44;
int D_800B0BFC, D_800B0C0C;
extern short *gCosTable;
extern short gSinTable[];
extern short D_800A88B4[];
extern int gTicks;
extern int ratan2(int, int);
int abs(int);

int SlideAlongWall(int x0, int y0, int z0, int x1, int y, int z1, Edge *a, Edge *b) {
    short d;
    short c;
    int px;
    short s;
    int vw;
    int nx;
    int pw;
    int nz;
    short ang;
    int len;
    int pz;
    int td;
    int h;
    int w;
    int u;

    ang = ratan2(b->x - a->x, b->z - a->z) & 0xFFF;
    c = gCosTable[-ang & 0xFFF] >> 2;
    s = gSinTable[-ang & 0xFFF] >> 2;
    D_800B0CE6 = ang;
    u = x1 - x0;
    w = z1 - z0;
    nx = (u * c + w * s) / 4096;
    h = (-(u * s) + w * c) / 4096;
    u = nx;
    w = h;
    if (!(a->lo == a->hi && b->lo == b->hi)) {
        nz = (-b->x + a->x) * s;
        len = b->z - a->z;
        px = (x1 >> 5) - a->x;
        pz = (z1 >> 5) - a->z;
        len = (nz + len * c) / 4096;
        nx = (px * c + pz * s) / 4096;
        pw = (-px * s + pz * c) / 4096;
        if (u != 0)
            pw += nx * w / u;
        td = a->lo << 5;
        h = ((b->lo - a->lo) << 5) / len;
        if (y + D_800B0DA4 < td + pw * h + D_800A88B4[gTicks] + 1)
            return 0;
        h = ((b->hi - a->hi) << 5) / len;
        if (y + D_800B0F62 > (a->hi << 5) + pw * h - D_800A88B4[gTicks] - 1)
            return 0;
        
    }
    nx = (D_800B0CF0 * c + D_800B0CFC * s) / 4096;
    vw = (-(D_800B0CF0 * s) + D_800B0CFC * c) / 4096;
    u = nx;
    w = vw;
    if (u < 0x100)
        u = 0x100;
    D_800B0C40 = abs(u);
    u = -u * D_800B0C30 / 16;
    d = D_800B0F68 - ang;
    if (d > 0x800)
        d -= 0x1000;
    else if (d < -0x800)
        d += 0x1000;
    D_800B0AC8 = d;
    if (d < 0) {
        if (d < -0x400)
            D_800B0B44 = -0x10;
        else
            D_800B0B44 = 0x10;
    } else if (d > 0) {
        if (d > 0x400)
            D_800B0B44 = 0x10;
        else
            D_800B0B44 = -0x10;
    } else
        D_800B0B44 = 0;
    c = gCosTable[ang] >> 2;
    s = gSinTable[ang] >> 2;
    nx = (u * c + w * s) / 4096;
    nz = (-(u * s) + w * c) / 4096;
    D_800B0CF0 = nx;
    D_800B0CFC = nz;
    D_800B0BFC = x0 + nx * gTicks;
    D_800B0C0C = z0 + nz * gTicks;
    return 1;
}
