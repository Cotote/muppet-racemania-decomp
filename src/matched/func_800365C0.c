#include "common.h"
/* DrawRacerBox - builds a shaded box (8 corners, 6 quads) around the racer, scaled by f468 (0..32), transforms
 * it by the racer's matrix and queues the quads (fading with f468). */
typedef struct {
    int x0, y0, z0;
    int x1, y1, z1;
    int x2, y2, z2;
    int x3, y3, z3;
    u8 u0, v0, r0, g0, b0;
    u8 u1, v1, r1, g1, b1;
    u8 u2, v2, r2, g2, b2;
    u8 u3, v3, r3, g3, b3;
    short f44, f46, f48;
    u8 f4A, f4B;
} Quad;
typedef struct {
    int x, y, z;
    u8 pad00C[0x188 - 0xC];
    u16 f188, f18A;
    u8 pad18C[0x1CC - 0x18C];
    u8 mtx[0x330 - 0x1CC];
    int f330;
    u8 pad334[4];
    int f338;
    u8 pad33C[4];
    int f340;
    u8 pad344[0x468 - 0x344];
    short f468;
} Player;
typedef struct { u8 f[6][4]; } Faces;
extern Quad D_800C2668[];
extern int gRotated[3];
extern Faces D_80020F3C;
extern void RotateOffset(int, int, int, void *);
extern void DrawFaces3D(Quad *, int, int, int, int, int);

void DrawRacerBox(Player *p) {
    int v[3][8];
    Faces fc;
    Quad *t;
    short h, i;
    int n;
    int a, b, c;
    short m;
    u8 col;

    fc = D_80020F3C;
    h = p->f188 + p->f18A;
    n = p->f468;
    if (n > 0x20)
        n = 0x20;
    m = n;
    a = -h / 2 * m;
    v[0][0] = v[0][3] = v[0][4] = v[0][7] = a / 32;
    b = h / 2 * m;
    v[2][0] = v[2][1] = v[2][4] = v[2][5] = b / 32;
    v[0][1] = v[0][2] = v[0][5] = v[0][6] = b / 32;
    v[2][2] = v[2][3] = v[2][6] = v[2][7] = a / 32;
    c = -(h + 0x40) * m;
    v[1][0] = v[1][1] = v[1][2] = v[1][3] = c / 32;
    v[1][4] = v[1][5] = v[1][6] = v[1][7] = 0;
    for (i = 0; i < 8; i++) {
        RotateOffset(v[0][i], v[1][i], v[2][i], p->mtx);
        v[0][i] = (p->f330 + gRotated[0]) >> 5;
        v[1][i] = (p->f338 + gRotated[1]) >> 5;
        v[2][i] = (p->f340 + gRotated[2]) >> 5;
    }
    col = 0x2C - p->f468;
    if (col > 0x20)
        col = 0x20;
    col *= 4;
    t = D_800C2668;
    for (i = 0; i < 6; i++) {
        t->x0 = v[0][fc.f[i][0]];
        t->y0 = v[1][fc.f[i][0]];
        t->z0 = v[2][fc.f[i][0]];
        t->u0 = 0;
        t->v0 = 0xC0;
        t->r0 = t->g0 = t->b0 = col;
        t->x1 = v[0][fc.f[i][1]];
        t->y1 = v[1][fc.f[i][1]];
        t->z1 = v[2][fc.f[i][1]];
        t->u1 = 0x1F;
        t->v1 = 0xC0;
        t->r1 = t->g1 = t->b1 = col;
        t->x2 = v[0][fc.f[i][2]];
        t->y2 = v[1][fc.f[i][2]];
        t->z2 = v[2][fc.f[i][2]];
        t->u2 = 0x1F;
        t->v2 = 0xDF;
        t->r2 = t->g2 = t->b2 = col;
        t->x3 = v[0][fc.f[i][3]];
        t->y3 = v[1][fc.f[i][3]];
        t->z3 = v[2][fc.f[i][3]];
        t->u3 = 0;
        t->v3 = 0xDF;
        t->r3 = t->g3 = t->b3 = col;
        t->f44 = 0x15;
        t->f46 = 0xC;
        t->f48 = 0x20;
        t->f4A = 1;
        t->f4B = 1;
        t++;
    }
    DrawFaces3D(D_800C2668, 6, p->f330 >> 5, p->f338 >> 5, p->f340 >> 5, -0x30);
}
