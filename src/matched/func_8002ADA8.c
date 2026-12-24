#include "common.h"
/* Note: dz is reused for the transformed depth (v.vz) further down. */
/* DrawGroundDecals - draws the 230 ground decals (skid marks/shadows, gDecals) that are within 0x30000
 * of the camera as POLY_FT4 quads: transforms the scaled corners with RotTransPers4, fades them out
 * with depth, clips against the screen box and adds `count` copies to the OT.
 * Hidden second function SubdivideFace: wraps the textured-quad emitter DivideGT4. */
#include "libgpu.h"
typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { int vx, vy, vz, pad; } VECTOR;
typedef struct { short vx, vy; } DVECTOR;
typedef struct {
    int x, y, z;
    short v[4][3];
    u8 u, w, v0, h;
    u8 clut, scale, count, alpha;
    short tpage;
    char pad[2];
} Decal;
typedef struct {
    int x, y, z;
    char pad[0x14];
    MATRIX m;
} Cam;
typedef struct { u16 tpage; u16 clut; char pad[0xC]; } TexInfo;
typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    u8 u0, v0; u16 clut;
    u8 r1, g1, b1, p1;
    short x1, y1;
    u8 u1, v1; u16 tpage;
    u32 rgb2;
    short x2, y2;
    u16 uv2; u16 pad2;
    u8 r3, g3, b3, p3;
    short x3, y3;
    u8 u3, v3; u16 pad3;
} POLY_GT4;
extern Decal gDecals[];
int gDrawDistance;
extern int *D_800B0A70;
extern short *D_800B0CA8;
extern char *gPrimEnd;
extern char *gPrimPtr;
extern TexInfo gTextures[];
extern short gViewX1, gViewX0, gViewY1, gViewY0;
extern int D_800E3A40[];
void TransMatrix(void *, void *);
void SetTransMatrix(void *);
int RotAverageNclip4(SVECTOR *, SVECTOR *, SVECTOR *, SVECTOR *, DVECTOR *, DVECTOR *, DVECTOR *, DVECTOR *,
                  int *, int *, int *);
char *DivideGT4(void *, void *, void *, void *, void *, void *, void *, void *, void *, void *, void *,
                    void *, char *, int, int *);

#define CAM cam
#define P ((POLY_FT4 *)gPrimPtr)

void DrawGroundDecals(void) {
    VECTOR v;
    SVECTOR rot;
    SVECTOR sv[4];
    DVECTOR xy[4];
    u8 uv[8];
    int p;
    int otz;
    int i, r, dx, dy, s;
    int dz;
    u8 a;
    u16 c;
    short k;
    Decal *d;
    Cam *cam;

    cam = (Cam *)0x1F800374;
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    *(short *)&uv[4] = 0;
    *(short *)&uv[6] = 0;
    d = gDecals;
    for (i = 0; i < 230; i++, d++) {
        if (d->count == 0 || d->scale == 0)
            continue;
        dx = d->x - CAM->x;
        if (dx < -0x30000 || dx > 0x30000)
            continue;
        dz = d->z - CAM->z;
        if (dz < -0x30000 || dz > 0x30000)
            continue;
        dy = d->y - CAM->y;
        if (dy < -0x30000 || dy > 0x30000)
            continue;
        v.vx = (dx * CAM->m.m[0][0] + dy * CAM->m.m[0][1] + dz * CAM->m.m[0][2]) / 0x20000;
        v.vy = (dx * CAM->m.m[1][0] + dy * CAM->m.m[1][1] + dz * CAM->m.m[1][2]) / 0x20000;
        v.vz = (dx * CAM->m.m[2][0] + dy * CAM->m.m[2][1] + dz * CAM->m.m[2][2]) / 0x20000;
        TransMatrix(&CAM->m, &v);
        SetTransMatrix(&CAM->m);
        uv[0] = d->u;
        uv[1] = d->v0;
        uv[2] = d->u + (d->w - 1);
        uv[3] = d->v0;
        uv[4] = d->u + (d->w - 1);
        uv[5] = d->v0 + (d->h - 1);
        uv[6] = d->u;
        uv[7] = d->v0 + (d->h - 1);
        s = d->scale;
        sv[0].vx = d->v[0][0] * s / 128;
        sv[0].vy = d->v[0][1] * s / 128;
        sv[0].vz = d->v[0][2] * s / 128;
        sv[1].vx = d->v[1][0] * s / 128;
        sv[1].vy = d->v[1][1] * s / 128;
        sv[1].vz = d->v[1][2] * s / 128;
        sv[2].vx = d->v[2][0] * s / 128;
        sv[2].vy = d->v[2][1] * s / 128;
        sv[2].vz = d->v[2][2] * s / 128;
        sv[3].vx = d->v[3][0] * s / 128;
        sv[3].vy = d->v[3][1] * s / 128;
        sv[3].vz = d->v[3][2] * s / 128;
        dz = v.vz;
        if (dz < 0x1000)
            a = d->alpha;
        else if (dz > 0x1800)
            a = 0;
        else
            a = d->alpha * (0x1800 - dz) / 2048;
        if (gPrimPtr + d->count * sizeof(POLY_GT4) >= gPrimEnd)
            continue;
        r = RotAverageNclip4(&sv[0], &sv[1], &sv[3], &sv[2], &xy[0], &xy[1], &xy[3], &xy[2], &p, &otz, &p);
        if (otz <= 0 || otz >= gDrawDistance - 1 || r <= 0)
            continue;
        if (xy[0].vx > gViewX1 && xy[1].vx > gViewX1 && xy[3].vx > gViewX1 && xy[2].vx > gViewX1)
            continue;
        if (xy[0].vx < gViewX0 && xy[1].vx < gViewX0 && xy[3].vx < gViewX0 && xy[2].vx < gViewX0)
            continue;
        if (xy[0].vy > gViewY1 && xy[1].vy > gViewY1 && xy[3].vy > gViewY1 && xy[2].vx > gViewY1)
            continue;
        if (xy[0].vy < gViewY0 && xy[1].vy < gViewY0 && xy[3].vy < gViewY0 && xy[2].vx < gViewY0)
            continue;
        if (uv[1] == 0x90)
            c = 0;
        else
            c = (uv[0] >> 6) | ((uv[1] & 0xC0) >> 4);
        for (k = 0; k < d->count; k++) {
            P->x0 = xy[0].vx;
            P->y0 = xy[0].vy;
            P->u0 = uv[0];
            P->v0 = uv[1];
            P->x1 = xy[1].vx;
            P->y1 = xy[1].vy;
            P->u1 = uv[2];
            P->v1 = uv[3];
            P->x2 = xy[3].vx;
            P->y2 = xy[3].vy;
            P->u2 = uv[6];
            P->v2 = uv[7];
            P->x3 = xy[2].vx;
            P->y3 = xy[2].vy;
            P->u3 = uv[4];
            P->v3 = uv[5];
            P->r0 = a;
            P->g0 = a;
            P->b0 = a;
            P->tpage = gTextures[d->clut].tpage + d->tpage;
            P->clut = gTextures[d->clut].clut + c;
            setPolyFT4(P);
            if (d->tpage == 0x60)
                setSemiTrans(P, 0);
            else
                setSemiTrans(P, 1);
            addPrim(D_800B0A70 + D_800B0CA8[otz * 2] / 4, gPrimPtr);
            gPrimPtr += sizeof(POLY_FT4);
        }
    }
}

void SubdivideFace(int z, POLY_GT4 *g, SVECTOR *sv, int arg3) {
    int w[3];
    int *q = D_800E3A40;

    *q = arg3;
    w[0] = (g->rgb2 & 0xFFFFFF) + (g->code << 24);
    w[1] = g->uv2 + (g->clut << 16);
    w[2] = *(u16 *)&g->u0 + (g->tpage << 16);
    gPrimPtr = DivideGT4(&sv[3], &sv[0], &sv[2], &sv[1], &w[1], &w[2], &g->u3, &g->u1, &w[0], &g->r0, &g->r3,
                               &g->r1, gPrimPtr, z, q);
}
