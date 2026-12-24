#include "common.h"
/* DrawRacerSheet - builds a flat 3x3-point sheet (e.g. a sail/flag) sized by the racer's f164..f16A and faded in
 * and out by f468, transforms it by the racer's second matrix and queues 4 front + 4 back quads with rotating UVs. */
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
    u8 pad00C[0x164 - 0xC];
    short f164, f166, f168, f16A;
    u8 pad16C[0x18C - 0x16C];
    u8 mtx[0x468 - 0x18C];
    short f468;
} Player;
typedef struct { u8 f[4][4]; } Faces;
extern Quad D_800C2668[];
extern int gRotated[3];
extern Faces D_80020F54;
extern void RotateOffset(int, int, int, void *);
extern void DrawFaces3D(Quad *, int, int, int, int, int);

/* Matching notes: one temp (tw) is used for both the u and w rotations; the colour stores pair
 * t->X0 with t[4].X0 (all 0x80, so the mirrored order would be the same). */
void DrawRacerSheet(Player *p) {
    int v[3][10];
    Faces fc;
    u8 u[4], w[4];
    Quad *t;
    short i, k;
    u8 tw;

    fc = D_80020F54;
    k = p->f468;
    if (k >= 16) {
        i = 300 - k;
        if (i > 16)
            i = 16;
        k = i;
    }
    v[0][0] = v[0][3] = v[0][6] = (p->f164 - 0x80) * k / 16;
    v[0][1] = v[0][4] = v[0][7] = 0;
    v[0][2] = v[0][5] = v[0][8] = (p->f166 + 0x80) * k / 16;
    v[2][0] = v[2][1] = v[2][2] = (p->f168 + 0x80) * k / 16;
    v[2][3] = v[2][4] = v[2][5] = 0;
    v[2][6] = v[2][7] = v[2][8] = (p->f16A - 0x80) * k / 16;
    t = D_800C2668;
    for (i = 0; i < 9; i++) {
        RotateOffset(v[0][i], 0, v[2][i], p->mtx);
        v[0][i] = (p->x + gRotated[0]) >> 5;
        v[1][i] = (p->y + gRotated[1]) >> 5;
        v[2][i] = (p->z + gRotated[2]) >> 5;
    }
    u[0] = 0x40;
    w[0] = 0xC0;
    u[1] = 0x7F;
    w[1] = 0xC0;
    u[2] = 0x7F;
    w[2] = 0xFF;
    u[3] = 0x40;
    w[3] = 0xFF;
    for (i = 0; i < 4; i++) {
        t->x0 = t[4].x3 = v[0][fc.f[i][0]];
        t->y0 = t[4].y3 = v[1][fc.f[i][0]];
        t->z0 = t[4].z3 = v[2][fc.f[i][0]];
        t->x1 = t[4].x2 = v[0][fc.f[i][1]];
        t->y1 = t[4].y2 = v[1][fc.f[i][1]];
        t->z1 = t[4].z2 = v[2][fc.f[i][1]];
        t->x2 = t[4].x1 = v[0][fc.f[i][2]];
        t->y2 = t[4].y1 = v[1][fc.f[i][2]];
        t->z2 = t[4].z1 = v[2][fc.f[i][2]];
        t->x3 = t[4].x0 = v[0][fc.f[i][3]];
        t->y3 = t[4].y0 = v[1][fc.f[i][3]];
        t->z3 = t[4].z0 = v[2][fc.f[i][3]];
        t->u0 = t[4].u3 = u[0];
        t->v0 = t[4].v3 = w[0];
        t->u1 = t[4].u2 = u[1];
        t->v1 = t[4].v2 = w[1];
        t->u2 = t[4].u1 = u[2];
        t->v2 = t[4].v1 = w[2];
        t->u3 = t[4].u0 = u[3];
        t->v3 = t[4].v0 = w[3];
        tw = u[3];
        u[3] = u[2];
        u[2] = u[1];
        u[1] = u[0];
        u[0] = tw;
        tw = w[3];
        w[3] = w[2];
        w[2] = w[1];
        w[1] = w[0];
        w[0] = tw;
        t->r0 = t->g0 = t->b0 = t[4].r0 = t[4].g0 = t[4].b0 = 0x80;
        t->r1 = t->g1 = t->b1 = t[4].r1 = t[4].g1 = t[4].b1 = 0x80;
        t->r2 = t->g2 = t->b2 = t[4].r2 = t[4].g2 = t[4].b2 = 0x80;
        t->r3 = t->g3 = t->b3 = t[4].r3 = t[4].g3 = t[4].b3 = 0x80;
        t->f44 = t[4].f44 = 0x14;
        t->f46 = t[4].f46 = 0xD;
        t->f48 = t[4].f48 = 0x60;
        t->f4A = t[4].f4A = 1;
        t->f4B = t[4].f4B = 1;
        t++;
    }
    DrawFaces3D(D_800C2668, 4, p->x >> 5, p->y >> 5, p->z >> 5, 0x20);
    DrawFaces3D(&D_800C2668[4], 4, p->x >> 5, p->y >> 5, p->z >> 5, -0x20);
}
