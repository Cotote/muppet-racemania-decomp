#include "common.h"
/* CheckWallHit - does the flat (x,z) move from point 1 to point 2 cross a wall edge in point 2's grid
 * cell? On a hit that SlideAlongWall confirms, remembers the edge (D_800B0DAC/ED0/ED8), sets
 * D_800B0F18 to 1 (2 if the bounce point also crosses a wall) and returns 1. Sibling of
 * LineHitsWall; x2/z2 are reused for the bounce point, which is what sets the register choice. */
typedef struct { int x, z; } V2;
typedef struct { u16 a, b; } Edge;
int D_800B0B6C, D_800B0B80, D_800B0BB4, D_800B0BBC, D_800B0BFC, D_800B0C0C, D_800B0D78, D_800B0D7C;
u8 *D_800B0E34;
u8 *D_800B0E7C;
u16 *D_800B0F40;
u8 *D_800B0F5C;
u8 *D_800B0F64;
u8 *D_800B0FB0;
u8 D_800B0F18;
Edge *D_800B0DAC;
V2 *D_800B0ED0;
V2 *D_800B0ED8;
extern short SlideAlongWall(int, int, int, int, int, int, V2 *, V2 *);
extern short LineHitsWall(int, int, int, int, int, int);
static inline short side(int px, int pz, int bx, int bz, int ax, int az) {
    if ((px - bx) * (az - bz) + (pz - bz) * (bx - ax) < 0)
        return 0;
    return 1;
}
int CheckWallHit(int x1, int y1, int z1, int x2, int y2, int z2) {
    short cx, cz, cell;
    short n;
    u16 *list;
    Edge *e;
    V2 *va, *vb;
    int x1s, z1s, x2s, z2s;
    D_800B0F18 = 0;
    D_800B0DAC = 0;
    x2s = x2 >> 5;
    if (x2s < D_800B0B6C) return 0;
    cx = (x2s - D_800B0B6C) / D_800B0BB4;
    if (cx >= D_800B0D78) return 0;
    z2s = z2 >> 5;
    if (z2s < D_800B0B80) return 0;
    cz = (z2s - D_800B0B80) / D_800B0BBC;
    if (cz >= D_800B0D7C) return 0;
    cell = cx + cz * D_800B0D78;
    n = D_800B0F64[cell];
    if (n == 0) return 0;
    x1s = x1 >> 5;
    z1s = z1 >> 5;
    list = (u16 *)(D_800B0E34 + D_800B0F40[cell]) + D_800B0FB0[cell];
    do {
        e = (Edge *)(D_800B0F5C + *list++);
        if (!(e->a & 1)) {
            va = (V2 *)(D_800B0E7C + e->a);
            vb = (V2 *)(D_800B0E7C + e->b);
            if (!side(x1s, z1s, vb->x, vb->z, va->x, va->z) &&
                side(x2s, z2s, vb->x, vb->z, va->x, va->z) &&
                side(x2s, z2s, vb->x, vb->z, x1s, z1s) &&
                side(x2s, z2s, x1s, z1s, va->x, va->z) &&
                SlideAlongWall(x1, y1, z1, x2, y2, z2, vb, va)) {
                D_800B0F18 = 1;
                D_800B0DAC = e;
                D_800B0ED0 = vb;
                D_800B0ED8 = va;
                x2 = D_800B0BFC;
                z2 = D_800B0C0C;
                if (LineHitsWall(x1, y1, z1, x2, y2, z2))
                    D_800B0F18 = 2;
                return 1;
            }
        }
        n--;
    } while (n != 0);
    return 0;
}
