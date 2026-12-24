#include "names.h"
/* IsRacerOnScreen - on-screen test for a racer: projects its position through the scratchpad camera
 * matrix (z, then x and y at 160/z) and checks the bounding radius against the screen window.
 * Notes: early `return 0`s (reorg turns them into branches to the epilogue with v0 = 0); the radius
 * constant goes through r (`r = 0x2800000; r /= z * 320`); r2 = (x << 11) + (x << 9) built in two steps. */
typedef struct {
    char pad0[0x374];
    int cx, cy, cz;
    char pad380[0x394 - 0x380];
    short m[3][3];
} Scratch;
#define SCRATCH ((Scratch *)0x1F800000)
typedef struct {
    char pad0[0x330];
    int x;
    int pad334;
    int y;
    int pad33C;
    int z;
} Obj;
extern short D_800B0A74;
extern short D_800B0E80;
extern short D_800B0E88;
extern short gViewX0;
extern short gViewY0;
extern short gViewX1;
extern short gViewY1;

int IsRacerOnScreen(Obj *o) {
    int dx, dy, dz;
    int z, r, r2, sx, sy, t, u;

    dx = (o->x - SCRATCH->cx) / 32;
    dy = (o->y - SCRATCH->cy) / 32;
    dz = (o->z - SCRATCH->cz) / 32;
    z = (dx * SCRATCH->m[2][0] + dy * SCRATCH->m[2][1] + dz * SCRATCH->m[2][2]) / 4096;
    if (z <= 0)
        return 0;
    u = (dx * SCRATCH->m[0][0] + dy * SCRATCH->m[0][1] + dz * SCRATCH->m[0][2]) / 4096 * 160 / z;
    r = 0x2800000;
    r /= z * 320;
    sx = D_800B0E80 + u;
    if (sx - r > gViewX1)
        return 0;
    if (sx + r < gViewX0)
        return 0;
    t = (dx * SCRATCH->m[1][0] + dy * SCRATCH->m[1][1] + dz * SCRATCH->m[1][2]) / 4096 * 160 / z;
    r2 = D_800B0A74 << 9;
    r2 = ((D_800B0A74 << 11) + r2 << 5) / (z << 12);
    sy = D_800B0E88 + t;
    if (sy - r2 <= gViewY1)
        return sy + r2 >= gViewY0;
    return 0;
}
