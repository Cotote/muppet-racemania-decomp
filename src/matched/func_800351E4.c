#include "names.h"
/* DrawMeshObjects - draws the grid-mesh objects (flags/banners).
 * Mode 2: each grid square is projected (GTE) and queued as a POLY_GT4.
 * Mode 1: squares are rotated into world space and handed to DrawFaces3D (max 32 per object).
 * Matches byte-for-byte with: GCC 2.7.2 -O2 -G8, maspsx 2.56, GNU as -G0
 * (only variables defined in this file use $gp; tools/verify.py --asG 0).
 */



typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct { short m[3][3]; int t[3]; } MATRIX;
typedef struct { int vx, vy, vz, pad; } VECTOR;
typedef struct { short vx, vy, vz, pad; } SVECTOR;

/* one point of the mesh grid: the 3D position lives at +8, its brightness in the pad slot */
typedef struct { int unk0, unk4; SVECTOR v; } GridVtx;

/* screen position written by the projection call (only the first 4 bytes are used here) */
typedef struct { short x, y; int unk4, unk8; } ScrXY;

/* Sony POLY_GT4: gouraud-shaded, textured four-corner polygon */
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

typedef struct { int x, y, z; } Vec3;
typedef struct { int unk0; Vec3 pts[1]; } PointList;

/* a world-space quad handed to DrawFaces3D */
typedef struct { u8 u, v, r, g, b; } QuadVtx;
typedef struct {
    Vec3 p[4];
    QuadVtx c[4];
    short unk44, unk46, unk48;
    u8 unk4A, unk4B;
} Quad;

typedef struct { u8 pad[0x15DC]; u32 ot[1]; } DrawBuf;

typedef struct { u8 pad[0x28]; int x, y, z; } Camera;

/* Sony libgpu primitive helpers, as in LIBGPU.H */
typedef struct { unsigned addr : 24; unsigned len : 8; u8 r0, g0, b0, code; } P_TAG;
#define setlen(p, _len)     (((P_TAG *)(p))->len = (u8)(_len))
#define setcode(p, _code)   (((P_TAG *)(p))->code = (u8)(_code))
#define setaddr(p, _addr)   (((P_TAG *)(p))->addr = (u32)(_addr))
#define getaddr(p)          (u32)(((P_TAG *)(p))->addr)
#define addPrim(ot, p)      setaddr(p, getaddr(ot)), setaddr(ot, p)
#define setPolyGT4(p)       setlen(p, 12), setcode(p, 0x3C)

s8 D_800AFEE0 = 0;   /* (defined in this module) */                 /* draw mode: 0 off, 1 world quads, 2 screen polys */
extern short gMode;
short D_800B0EC8;              /* grid width (points) */
short D_800B0ECA;              /* grid height (points) */
s8 D_800B0E94;                 /* number of mesh objects */
typedef struct { short s, pad; } Scale;
Scale D_800B0E58[2];                  /* per-object scale */
extern MATRIX D_800C3008;
extern PointList *D_800D1C6C;
extern Camera *gCamera;
extern Quad D_800C2668[];
extern short D_800B0AA0[];            /* per-object angle */
extern u16 gSinTable[];              /* sine table */
extern u16 *gCosTable;           /* cosine table */
extern GridVtx D_800D6CB0[];
extern short gViewX0, gViewY0, gViewX1, gViewY1;  /* screen clip box */
extern POLY_GT4 *gPrimPtr;     /* next free primitive */
extern u32 gPrimEnd;           /* end of primitive buffer */
typedef struct { u16 tpage; u16 clut; } TexInfo;
extern TexInfo D_800DFF10;
extern s8 gViewIndex;            /* which draw buffer */
extern DrawBuf *D_800B0A70;

extern void SetRotMatrix(MATRIX *);
extern void TransMatrix(MATRIX *, VECTOR *);
extern void SetTransMatrix(MATRIX *);
extern int RotTransPers4(SVECTOR *, SVECTOR *, SVECTOR *, SVECTOR *, ScrXY *, ScrXY *, ScrXY *, ScrXY *, int *, int *);
extern void DrawFaces3D(Quad *, short, int, int, int, int);

#define gPrim gPrimPtr

void DrawMeshObjects(void) {
    SVECTOR unused;     /* never touched, but the original reserves 8 bytes here */
    ScrXY s[4];
    VECTOR zero;
    MATRIX rot;
    MATRIX m;
    int p, flag;
    Quad *q;
    short count;
    short sn;
    short cs;
    short du;
    short dv;
    short i;
    short row;
    short col;
    int cx;
    int cy;
    int cz;
    GridVtx *a;
    GridVtx *b;
    GridVtx *c;
    GridVtx *d;
    int x;
    int y;
    int z;
    int nx;
    int nz;

    if (D_800AFEE0 == 0 || (D_800AFEE0 == 2 && gMode != 12)) {
        return;
    }
    du = 0x100 / (D_800B0EC8 - 1);
    dv = 0x100 / (D_800B0ECA - 1);
    rot = D_800C3008;
    SetRotMatrix(&rot);
    zero.vx = 0;
    zero.vy = 0;
    zero.vz = 0;
    TransMatrix(&m, &zero);
    SetTransMatrix(&m);

    for (i = 0; i < D_800B0E94; i++) {
        if (D_800AFEE0 == 1) {
            cx = (D_800D1C6C->pts[i * 2].x + D_800D1C6C->pts[i * 2 + 1].x) / 2;
            nx = cx - (gCamera->x >> 5);   /* the original reuses nx/nz as scratch here */
            cy = (D_800D1C6C->pts[i * 2].y + D_800D1C6C->pts[i * 2 + 1].y) / 2;
            cz = (D_800D1C6C->pts[i * 2].z + D_800D1C6C->pts[i * 2 + 1].z) / 2;
            if ((u32)(nx + 0x2000) > 0x4000) continue;
            nz = cz - (gCamera->z >> 5);
            if ((u32)(nz + 0x2000) > 0x4000) continue;
            if ((u32)(cy - (gCamera->y >> 5) + 0x2000) > 0x4000) continue;
            q = D_800C2668;
            count = 0;
            sn = (short)gSinTable[D_800B0AA0[i]] >> 2;
            cs = (short)gCosTable[D_800B0AA0[i]] >> 2;
        }
        for (row = 0; row < D_800B0ECA - 1; row++) {
            for (col = 0; col < D_800B0EC8 - 1; col++) {
                a = &D_800D6CB0[row * D_800B0EC8 + col];
                b = a + 1;
                d = a + D_800B0EC8 + 1;
                c = a + D_800B0EC8;
                if (D_800AFEE0 == 2) {
                    if (RotTransPers4(&a->v, &b->v, &c->v, &d->v, &s[0], &s[1], &s[2], &s[3], &p, &flag) <= 0) continue;
                    if (s[0].x < gViewX0 && s[1].x < gViewX0 && s[2].x < gViewX0 && s[3].x < gViewX0) continue;
                    if (s[0].x > gViewX1 && s[1].x > gViewX1 && s[2].x > gViewX1 && s[3].x > gViewX1) continue;
                    if (s[0].y < gViewY0 && s[1].y < gViewY0 && s[2].y < gViewY0 && s[3].y < gViewY0) continue;
                    if (s[0].y > gViewY1 && s[1].y > gViewY1 && s[2].y > gViewY1 && s[3].y > gViewY1) continue;
                    if ((u32)(gPrim + 1) >= gPrimEnd) continue;
                    gPrim->x0 = s[0].x;
                    gPrim->y0 = s[0].y;
                    gPrim->x1 = s[1].x;
                    gPrim->y1 = s[1].y;
                    gPrim->x2 = s[2].x;
                    gPrim->y2 = s[2].y;
                    gPrim->x3 = s[3].x;
                    gPrim->y3 = s[3].y;
                    gPrim->r0 = a->v.pad / 4;
                    gPrim->g0 = a->v.pad / 2;
                    gPrim->b0 = a->v.pad;
                    gPrim->r1 = b->v.pad / 4;
                    gPrim->g1 = b->v.pad / 2;
                    gPrim->b1 = b->v.pad;
                    gPrim->r2 = c->v.pad / 4;
                    gPrim->g2 = c->v.pad / 2;
                    gPrim->b2 = c->v.pad;
                    gPrim->r3 = d->v.pad / 4;
                    gPrim->g3 = d->v.pad / 2;
                    gPrim->b3 = d->v.pad;
                    gPrim->u0 = gPrim->u2 = col * du;
                    gPrim->v0 = gPrim->v1 = row * dv;
                    gPrim->u1 = gPrim->u3 = gPrim->u0 + (du - 1);
                    gPrim->v2 = gPrim->v3 = gPrim->v0 + (dv - 1);
                    gPrim->tpage = D_800DFF10.tpage + 0x60;
                    gPrim->clut = D_800DFF10.clut;
                    setPolyGT4(gPrim);
                    addPrim(&D_800B0A70[gViewIndex].ot[0], gPrim);
                    gPrim++;
                } else if (count < 32) {
#define XFORM(V, N)                                                     \
                    if (i > 0) {                                        \
                        x = V->v.vx * D_800B0E58[i].s / D_800B0E58[0].s; \
                        y = V->v.vy * D_800B0E58[i].s / D_800B0E58[0].s; \
                        z = V->v.vz * D_800B0E58[i].s / D_800B0E58[0].s; \
                    } else {                                            \
                        x = V->v.vx;                                    \
                        y = V->v.vy;                                    \
                        z = V->v.vz;                                    \
                    }                                                   \
                    nx = (x * cs + z * sn) / 4096;                      \
                    nz = (-x * sn + z * cs) / 4096;                     \
                    q->p[N].x = cx + nx;                                \
                    q->p[N].y = cy + y;                                 \
                    q->p[N].z = cz + nz;
                    XFORM(a, 0)
                    XFORM(b, 1)
                    XFORM(d, 2)
                    XFORM(c, 3)
                    if (col == 1 || col == 2 || col == D_800B0EC8 - 4 || col == D_800B0EC8 - 3) {
                        if (col == 1 || col == D_800B0EC8 - 4) {
                            q->c[0].u = 0;
                        } else {
                            q->c[0].u = 32;
                        }
                        q->c[0].v = row ? 0xA0 : 0x80;
                    } else {
                        q->c[0].u = 64;
                        q->c[0].v = 16;
                    }
                    q->c[1].u = q->c[0].u + 31;
                    q->c[1].v = q->c[0].v;
                    q->c[2].u = q->c[0].u + 31;
                    q->c[2].v = q->c[0].v + 31;
                    q->c[3].u = q->c[0].u;
                    q->c[3].v = q->c[0].v + 31;
                    q->c[0].r = q->c[0].g = q->c[0].b = a->v.pad;
                    q->c[1].r = q->c[1].g = q->c[1].b = b->v.pad;
                    q->c[2].r = q->c[2].g = q->c[2].b = d->v.pad;
                    q->c[3].r = q->c[3].g = q->c[3].b = c->v.pad;
                    q->unk44 = 0x15;
                    q->unk46 = 8;
                    q->unk48 = 0x60;
                    q->unk4A = 0;
                    q->unk4B = 1;
                    q++;
                    count++;
                }
            }
        }
        if (D_800AFEE0 == 1) {
            DrawFaces3D(D_800C2668, count, cx, cy, cz, -32);
        }
    }
}
