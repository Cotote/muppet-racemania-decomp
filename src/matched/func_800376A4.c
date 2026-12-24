#include "common.h"
/* DrawExhaustFlames - builds the two flame triangles of racer p's exhaust into D_800C2668: corners from the
 * racer matrix (RotateOffset offsets by the f164..f16A spreads), colour from f310, then draws them.
 * Note: `t--` before the final call (not `t - 1`) gives t the longer live range / s-reg order of the original. */
typedef struct {
    int x0, y0, z0;
    int x1, y1, z1;
    int x2, y2, z2;
    int pad24[3];
    u8 u0, v0, r0, g0, b0;
    u8 u1, v1, r1, g1, b1;
    u8 u2, v2, r2, g2, b2;
    u8 pad3F[5];
    short f44, f46, f48;
    u8 f4A, f4B;
} Tri;
typedef struct {
    int x, y, z;
    u8 pad00C[0x164 - 0xC];
    u16 f164, f166, f168, f16A;
    u8 pad16C[2];
    short f16E;
    u8 pad170[0x1AC - 0x170];
    u8 mtx[0x300 - 0x1AC];
    int f300, f304, f308;
    u8 pad30C[4];
    int f310;
} Player;
extern Tri D_800C2668[];
extern int gRotated[3];
extern void RotateOffset(int, int, int, void *);
extern void DrawFaces3D(Tri *, int, int, int, int, int);

void DrawExhaustFlames(Player *p) {
    Tri *t;
    short a, b;

    a = p->f166 - p->f164;
    b = p->f168 - p->f16A;
    t = D_800C2668;
    RotateOffset(-a / 4, -p->f16E, 0, p->mtx);
    t->x0 = (p->x + gRotated[0]) >> 5;
    t->y0 = (p->y + gRotated[1]) >> 5;
    t->z0 = (p->z + gRotated[2]) >> 5;
    t->u0 = 0x6F;
    t->v0 = 0xAF;
    t->r0 = t->g0 = t->b0 = p->f310 / 4;
    RotateOffset(a / 4, -p->f16E, 0, p->mtx);
    t->x1 = (p->x + gRotated[0]) >> 5;
    t->y1 = (p->y + gRotated[1]) >> 5;
    t->z1 = (p->z + gRotated[2]) >> 5;
    t->u1 = 0x79;
    t->v1 = 0xAF;
    t->r1 = t->g1 = t->b1 = p->f310 / 4;
    t->x2 = p->f300 >> 5;
    t->y2 = p->f304 >> 5;
    t->z2 = p->f308 >> 5;
    t->u2 = 0x74;
    t->v2 = 0xB9;
    t->r2 = t->g2 = t->b2 = p->f310;
    t->f44 = 0x14;
    t->f46 = 9;
    t->f48 = 0x20;
    t->f4A = 0;
    t->f4B = 0;
    t++;
    RotateOffset(0, -p->f16E, -b / 4, p->mtx);
    t->x0 = (p->x + gRotated[0]) >> 5;
    t->y0 = (p->y + gRotated[1]) >> 5;
    t->z0 = (p->z + gRotated[2]) >> 5;
    t->u0 = 0x6F;
    t->v0 = 0xAF;
    t->r0 = t->g0 = t->b0 = p->f310 / 4;
    RotateOffset(0, -p->f16E, b / 4, p->mtx);
    t->x1 = (p->x + gRotated[0]) >> 5;
    t->y1 = (p->y + gRotated[1]) >> 5;
    t->z1 = (p->z + gRotated[2]) >> 5;
    t->u1 = 0x79;
    t->v1 = 0xAF;
    t->r1 = t->g1 = t->b1 = p->f310 / 4;
    t->x2 = p->f300 >> 5;
    t->y2 = p->f304 >> 5;
    t->z2 = p->f308 >> 5;
    t->u2 = 0x74;
    t->v2 = 0xB9;
    t->r2 = t->g2 = t->b2 = p->f310;
    t->f44 = 0x14;
    t->f46 = 9;
    t->f48 = 0x20;
    t->f4A = 0;
    t->f4B = 0;
    t--;
    DrawFaces3D(t, 2, p->x >> 5, p->y >> 5, p->z >> 5, 0);
}
