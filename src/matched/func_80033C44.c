#include "common.h"
#include "libgpu.h"
typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    u8 u0, v0; u16 clut;
    u8 r1, g1, b1, p1;
    short x1, y1;
    u8 u1, v1; u16 tpage;
    u8 r2, g2, b2, p2;
    short x2, y2;
    u8 u2, v2; u16 pad2;
    u8 r3, g3, b3, p3;
    short x3, y3;
    u8 u3, v3; u16 pad3;
} POLY_GT4;
#define setPolyGT4(p) setlen(p, 12), setcode(p, 0x3C)
typedef struct { short vx, vy; } DVECTOR;
typedef struct {
    u8 pad[0x28];
    short tpage;   /* 0x28 */
    short fade;    /* 0x2A */
    u8 tex;        /* 0x2C */
    u8 clut;       /* 0x2D */
    u8 pad2E;
    u8 flags;      /* 0x2F */
    u8 pad30;
    u8 r, g, b;    /* 0x31 */
} Mat;
typedef struct { u16 tpage; u16 clut; char pad[12]; } TexInfo;
extern int gDrawDistance;
extern short gViewX0, gViewY0, gViewX1, gViewY1;
extern int *D_800B0A70;
extern short *D_800B0CA8;
extern char *gPrimPtr;
extern TexInfo gTextures[];
int RotAverage4(void *, void *, void *, void *, DVECTOR *, DVECTOR *, DVECTOR *, DVECTOR *, int *, int *);

#define P ((POLY_GT4 *)gPrimPtr)

void DrawQuad3D(void *v0, void *v1, void *v2, void *v3, u8 *uv0, u8 *uv1, u8 *uv2, u8 *uv3, Mat *m) {
    DVECTOR s[4];
    int p, flag;
    int z;
    u8 r, g, b;

    z = RotAverage4(v0, v1, v2, v3, &s[0], &s[1], &s[2], &s[3], &p, &flag);
    if (z > 0 && z < gDrawDistance - 1
        && !(s[0].vx > gViewX1 && s[1].vx > gViewX1 && s[2].vx > gViewX1 && s[3].vx > gViewX1)
        && !(s[0].vx < gViewX0 && s[1].vx < gViewX0 && s[2].vx < gViewX0 && s[3].vx < gViewX0)
        && !(s[0].vy > gViewY1 && s[1].vy > gViewY1 && s[2].vy > gViewY1 && s[3].vy > gViewY1)
        && !(s[0].vy < gViewY0 && s[1].vy < gViewY0 && s[2].vy < gViewY0 && s[3].vy < gViewY0)) {
        setPolyGT4(P);
        P->x0 = s[0].vx; P->y0 = s[0].vy;
        P->x1 = s[1].vx; P->y1 = s[1].vy;
        P->x2 = s[2].vx; P->y2 = s[2].vy;
        P->x3 = s[3].vx; P->y3 = s[3].vy;
        P->u0 = uv0[0]; P->v0 = uv0[1];
        P->u1 = uv1[0]; P->v1 = uv1[1];
        P->u2 = uv2[0]; P->v2 = uv2[1];
        P->u3 = uv3[0]; P->v3 = uv3[1];
        if (m->flags & 1) {
            P->r0 = m->r; P->g0 = m->g; P->b0 = m->b;
            P->r1 = m->r; P->g1 = m->g; P->b1 = m->b;
            P->r2 = 0; P->g2 = 0; P->b2 = 0;
            P->r3 = 0; P->g3 = 0; P->b3 = 0;
        } else {
            if (m->flags & 2 && m->fade < 16) {
                r = m->r * m->fade / 16;
                g = m->g * m->fade / 16;
                b = m->b * m->fade / 16;
            } else {
                r = m->r;
                g = m->g;
                b = m->b;
            }
            P->r0 = r; P->g0 = g; P->b0 = b;
            P->r1 = r; P->g1 = g; P->b1 = b;
            P->r2 = r; P->g2 = g; P->b2 = b;
            P->r3 = r; P->g3 = g; P->b3 = b;
        }
        P->clut = gTextures[m->tex].clut + m->clut;
        P->tpage = gTextures[m->tex].tpage + m->tpage;
        if (m->tpage == 0x60) setSemiTrans(P, 0);
        else setSemiTrans(P, 1);
        addPrim(D_800B0A70 + D_800B0CA8[z * 2] / 4, gPrimPtr);
        gPrimPtr += sizeof(POLY_GT4);
    }
}
