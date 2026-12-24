#include "common.h"
#include "libgpu.h"
/* DrawFaces3D - draws `n` gouraud-textured faces (quads or triangles) of a world object at (x, y, z)
 * when it is within 0x2000 of the camera: sets the object's translation, transforms each face with
 * RotTransPers3/4 (flag 2 = with the extra flag test), clips it against the screen box and adds it
 * to the OT at its depth (+ `bias`, clamped). Sibling of DrawModelGT4Ofs. */
typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { int vx, vy, vz, pad; } VECTOR;
typedef struct { short vx, vy; } DVECTOR;
typedef struct {
    int v[4][3];
    u8 u0, v0, r0, g0, b0;
    u8 u1, v1, r1, g1, b1;
    u8 u2, v2, r2, g2, b2;
    u8 u3, v3, r3, g3, b3;
    short clut;
    u16 clutofs;
    short tpage;
    s8 flag;
    s8 quad;
} Face;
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
} POLY_GT3;
typedef struct { u16 tpage; u16 clut; char pad[0xC]; } TexInfo;
extern char *gPrimPtr;
extern char *gPrimEnd;
extern int *D_800B0A70;
extern short *D_800B0CA8;
extern TexInfo gTextures[];
extern short gViewX0, gViewY0, gViewX1, gViewY1;
void SetRotMatrix(void *);
void TransMatrix(void *, VECTOR *);
void SetTransMatrix(void *);
int RotAverageNclip4(SVECTOR *, SVECTOR *, SVECTOR *, SVECTOR *, DVECTOR *, DVECTOR *, DVECTOR *, DVECTOR *, int *, int *, int *);
int RotAverage4(SVECTOR *, SVECTOR *, SVECTOR *, SVECTOR *, DVECTOR *, DVECTOR *, DVECTOR *, DVECTOR *, int *, int *);
int RotAverageNclip3(SVECTOR *, SVECTOR *, SVECTOR *, DVECTOR *, DVECTOR *, DVECTOR *, int *, int *, int *);
int RotAverage3(SVECTOR *, SVECTOR *, SVECTOR *, DVECTOR *, DVECTOR *, DVECTOR *, int *, int *);

#define CAMX (*(int *)0x1F800384)
#define CAMY (*(int *)0x1F800388)
#define CAMZ (*(int *)0x1F80038C)
#define M ((short *)0x1F800394)
#define P4 ((POLY_GT4 *)gPrimPtr)
#define P3 ((POLY_GT3 *)gPrimPtr)

void DrawFaces3D(Face *e, short n, int x, int y, int z, short bias) {
    VECTOR v;
    SVECTOR sv[4];
    DVECTOR xy[4];
    int p, otz, flag, ret;
    int dx, dy, dz;
    short i;

    if (gPrimPtr + n * sizeof(POLY_GT4) >= gPrimEnd)
        return;
    dx = x - CAMX;
    if (dx < -0x2000 || dx > 0x2000)
        return;
    dz = z - CAMZ;
    if (dz < -0x2000 || dz > 0x2000)
        return;
    dy = y - CAMY;
    if (dy < -0x2000 || dy > 0x2000)
        return;
    v.vx = (dx * M[0] + dy * M[1] + dz * M[2]) / 4096;
    v.vy = (dx * M[3] + dy * M[4] + dz * M[5]) / 4096;
    v.vz = (dx * M[6] + dy * M[7] + dz * M[8]) / 4096;
    SetRotMatrix(M);
    TransMatrix(M, &v);
    SetTransMatrix(M);
    for (i = 0; i < n; i++, e++) {
        sv[0].vx = e->v[0][0] - x;
        sv[0].vy = e->v[0][1] - y;
        sv[0].vz = e->v[0][2] - z;
        sv[1].vx = e->v[1][0] - x;
        sv[1].vy = e->v[1][1] - y;
        sv[1].vz = e->v[1][2] - z;
        sv[2].vx = e->v[2][0] - x;
        sv[2].vy = e->v[2][1] - y;
        sv[2].vz = e->v[2][2] - z;
        if (e->quad != 0) {
            sv[3].vx = e->v[3][0] - x;
            sv[3].vy = e->v[3][1] - y;
            sv[3].vz = e->v[3][2] - z;
            if (e->flag != 0)
                ret = RotAverageNclip4(&sv[0], &sv[1], &sv[3], &sv[2], &xy[0], &xy[1], &xy[3], &xy[2], &p, &otz, &flag);
            else
                otz = RotAverage4(&sv[0], &sv[1], &sv[3], &sv[2], &xy[0], &xy[1], &xy[3], &xy[2], &ret, &flag);
            if (xy[0].vx < gViewX0 && xy[1].vx < gViewX0 && xy[2].vx < gViewX0 && xy[3].vx < gViewX0)
                continue;
            if (xy[0].vx > gViewX1 && xy[1].vx > gViewX1 && xy[2].vx > gViewX1 && xy[3].vx > gViewX1)
                continue;
            if (xy[0].vy < gViewY0 && xy[1].vy < gViewY0 && xy[2].vy < gViewY0 && xy[3].vy < gViewY0)
                continue;
            if (xy[0].vy > gViewY1 && xy[1].vy > gViewY1 && xy[2].vy > gViewY1 && xy[3].vy > gViewY1)
                continue;
            if (otz <= 0 || otz >= 12000 || (e->flag != 0 && ret <= 0))
                continue;
            if (bias != 0) {
                otz += bias;
                if (otz < 0)
                    otz = 0;
                else if (otz >= 12000)
                    otz = 11999;
            }
            setlen(P4, 12);
            setcode(P4, 0x3C);
            P4->x0 = xy[0].vx;
            P4->y0 = xy[0].vy;
            P4->x1 = xy[1].vx;
            P4->y1 = xy[1].vy;
            P4->x2 = xy[3].vx;
            P4->y2 = xy[3].vy;
            P4->x3 = xy[2].vx;
            P4->y3 = xy[2].vy;
            P4->u0 = e->u0;
            P4->v0 = e->v0;
            P4->u1 = e->u1;
            P4->v1 = e->v1;
            P4->u2 = e->u3;
            P4->v2 = e->v3;
            P4->u3 = e->u2;
            P4->v3 = e->v2;
            P4->r0 = e->r0;
            P4->g0 = e->g0;
            P4->b0 = e->b0;
            P4->r1 = e->r1;
            P4->g1 = e->g1;
            P4->b1 = e->b1;
            P4->r2 = e->r3;
            P4->g2 = e->g3;
            P4->b2 = e->b3;
            P4->r3 = e->r2;
            P4->g3 = e->g2;
            P4->b3 = e->b2;
            P4->clut = gTextures[e->clut].clut + e->clutofs;
            P4->tpage = gTextures[e->clut].tpage + e->tpage;
            if (e->tpage == 0x60)
                setSemiTrans(P4, 0);
            else
                setSemiTrans(P4, 1);
            addPrim(D_800B0A70 + D_800B0CA8[otz * 2] / 4, gPrimPtr);
            gPrimPtr += sizeof(POLY_GT4);
        } else {
            if (e->flag != 0)
                ret = RotAverageNclip3(&sv[0], &sv[1], &sv[2], &xy[0], &xy[1], &xy[2], &p, &otz, &flag);
            else
                otz = RotAverage3(&sv[0], &sv[1], &sv[2], &xy[0], &xy[1], &xy[2], &ret, &flag);
            if (xy[0].vx < gViewX0 && xy[1].vx < gViewX0 && xy[2].vx < gViewX0)
                continue;
            if (xy[0].vx > gViewX1 && xy[1].vx > gViewX1 && xy[2].vx > gViewX1)
                continue;
            if (xy[0].vy < gViewY0 && xy[1].vy < gViewY0 && xy[2].vy < gViewY0)
                continue;
            if (xy[0].vy > gViewY1 && xy[1].vy > gViewY1 && xy[2].vy > gViewY1)
                continue;
            if (otz <= 0 || otz >= 12000 || (e->flag != 0 && ret <= 0))
                continue;
            if (bias != 0) {
                otz += bias;
                if (otz < 0)
                    otz = 0;
                else if (otz >= 12000)
                    otz = 11999;
            }
            setlen(P3, 12);
            setcode(P3, 0x3C);
            P3->x0 = xy[0].vx;
            P3->y0 = xy[0].vy;
            P3->x1 = xy[1].vx;
            P3->y1 = xy[1].vy;
            P3->x2 = xy[2].vx;
            P3->y2 = xy[2].vy;
            P3->u0 = e->u0;
            P3->v0 = e->v0;
            P3->u1 = e->u1;
            P3->v1 = e->v1;
            P3->u2 = e->u2;
            P3->v2 = e->v2;
            P3->r0 = e->r0;
            P3->g0 = e->g0;
            P3->b0 = e->b0;
            P3->r1 = e->r1;
            P3->g1 = e->g1;
            P3->b1 = e->b1;
            P3->r2 = e->r2;
            P3->g2 = e->g2;
            P3->b2 = e->b2;
            P3->clut = gTextures[e->clut].clut + e->clutofs;
            P3->tpage = gTextures[e->clut].tpage + e->tpage;
            if (e->tpage == 0x60)
                setSemiTrans(P3, 0);
            else
                setSemiTrans(P3, 1);
            addPrim(D_800B0A70 + D_800B0CA8[otz * 2] / 4, gPrimPtr);
            gPrimPtr += sizeof(POLY_GT3);
        }
    }
}
