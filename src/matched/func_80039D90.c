#include "names.h"
/* DrawSceneryModel - draws a textured quad model (e.g. track scenery) as POLY_GT4s.
 * Modes 0/1: vertices are pre-projected into the scratchpad by ProjectModelVerts (rows 0x60 apart,
 * depths at 0x1F800100); mode 0 also back-face culls with NormalClip (NormalClip) ^ D_800B0D14,
 * and arg0->mirror flips the winding. Modes >=2: each face corner is transformed with its object's
 * matrix (SetRotMatrix/SetTransMatrix + RotTransPers), the 4th straight into the primitive's xy2;
 * mode 2 culls back faces. Faces are depth/screen-clipped against gDrawDistance and the y range from
 * D_800B0A98, coloured through GteDepthCueLight when arg1 >= 0, and added to the D_800B0A70 OT.
 * Matches byte-for-byte with: GCC 2.7.2 -O2 -G8, maspsx 2.56, GNU as -G0
 *   verify.py: EXACT DrawSceneryModel: all 8412 bytes identical at 0x80039D90
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct { short m[3][3]; int t[3]; } MATRIX;
typedef struct { short vx, vy, vz, pad; } SVECTOR;

/* screen point in the scratchpad (also passed as a packed long) */
typedef union { int xy; struct { short x, y; } s; } Pt;
typedef union { u16 uv; struct { u8 u, v; } b; } UV;

/* POLY_GT4 */
typedef struct {
    u32 tag;
    int c0;
    Pt xy0;
    UV uv0; u16 clut;
    int c1;
    Pt xy1;
    UV uv1; u16 tpage;
    int c2;
    Pt xy2;
    UV uv2; u16 pad2;
    int c3;
    Pt xy3;
    UV uv3; u16 pad3;
} Prim;

typedef struct { short obj, vtx, unk4; u16 uv; } FaceV;
typedef struct {
    union { int c; struct { u8 b0, b1, b2, flag; } b; } c0;  /* 0x00 */
    FaceV v[4];                                             /* 0x04 */
    int c1;                                                 /* 0x24 */
    int c2;                                                 /* 0x28 */
    union { int c; struct { u16 lo, tex; } t; } c3;         /* 0x2C */
} Face;

typedef struct {
    u8 pad0[0x20];
    Face *faces;    /* 0x20 */
    u8 pad24[4];
    short mode;     /* 0x28 */
    short mirror;   /* 0x2A */
    u8 pad2C[8];
    short objBase;  /* 0x34 */
} Model;

typedef struct { short unk0; u16 mtx; SVECTOR v[1]; } Obj;
typedef struct { MATRIX m; u8 pad[0x6C - 0x20]; } Mtx;
typedef struct { u16 tpage; u16 clut; u8 pad[12]; } TexInfo;

typedef struct { unsigned addr : 24; unsigned len : 8; u8 r0, g0, b0, code; } P_TAG;
#define setlen(p, _len)     (((P_TAG *)(p))->len = (u8)(_len))
#define setcode(p, _code)   (((P_TAG *)(p))->code = (u8)(_code))
#define setaddr(p, _addr)   (((P_TAG *)(p))->addr = (u32)(_addr))
#define getaddr(p)          (u32)(((P_TAG *)(p))->addr)
#define addPrim(ot, p)      setaddr(p, getaddr(ot)), setaddr(ot, p)

int D_800B0A98;
extern u32 *D_800B0A70;
extern short *D_800B0CA8;
extern int gDrawDistance;
extern int D_800B0D14;
extern Prim *gPrimPtr;
extern Obj *D_800B3978[];
extern Mtx D_800BC6A0[];
extern TexInfo gTextures[];

extern void ProjectModelVerts(Model *);
extern void SetRotMatrix(MATRIX *);
extern void SetTransMatrix(MATRIX *);
extern int RotTransPers(SVECTOR *, Pt *, int *, int *);
extern int NormalClip(int, int, int);
extern int GteDepthCueLight(int, int, int, int);

#define gPrim gPrimPtr
#define SXY ((Pt *)0x1F800000)
#define SZ ((int *)0x1F800100)

#define ZOK(z) ((z) > 0 && (z) / 2 < gDrawDistance)
#define XOK(A, B, C, D) ((A).s.x < 0x201 || (B).s.x < 0x201 || (C).s.x < 0x201 || (D).s.x < 0x201)
#define XOK2(A, B, C, D) ((A).s.x >= 0 || (B).s.x >= 0 || (C).s.x >= 0 || (D).s.x >= 0)
#define YOK(A, B, C, D) ((A).s.y <= ymax || (B).s.y <= ymax || (C).s.y <= ymax || (D).s.y <= ymax)
#define YOK2(A, B, C, D) ((A).s.y >= ymin || (B).s.y >= ymin || (C).s.y >= ymin || (D).s.y >= ymin)

#define FILL(OTZ)                                                           \
    gPrim->uv0.uv = r->v[0].uv;                                             \
    gPrim->uv1.uv = r->v[1].uv;                                             \
    gPrim->uv2.uv = r->v[3].uv;                                             \
    gPrim->uv3.uv = r->v[2].uv;                                             \
    t = (r->c3.t.tex >> 8) & 0x1F;                                          \
    gPrim->clut = gTextures[t].clut + (gPrim->uv0.b.u >> 6) + ((gPrim->uv0.b.v & 0xC0) >> 4); \
    gPrim->tpage = gTextures[t].tpage + ((r->c3.t.tex >> 8) & 0x60);     \
    if (arg1 >= 0) {                                                        \
        gPrim->c0 = GteDepthCueLight(r->c0.c, arg1, arg2, arg3);               \
        gPrim->c1 = GteDepthCueLight(r->c1, arg1, arg2, arg3);                 \
        gPrim->c2 = GteDepthCueLight(r->c3.c, arg1, arg2, arg3);               \
        gPrim->c3 = GteDepthCueLight(r->c2, arg1, arg2, arg3);                 \
    } else {                                                                \
        gPrim->c0 = r->c0.c;                                                \
        gPrim->c1 = r->c1;                                                  \
        gPrim->c2 = r->c3.c;                                                \
        gPrim->c3 = r->c2;                                                  \
    }                                                                       \
    addPrim(&D_800B0A70[D_800B0CA8[OTZ] / 4], gPrim);                       \
    gPrim++;

#define DRAW4(A, B, C, D, OTZ)                                              \
    setlen(gPrim, 12);                                                      \
    setcode(gPrim, 0x3C);                                                   \
    gPrim->xy0.xy = (A).xy;                                                 \
    gPrim->xy1.xy = (B).xy;                                                 \
    gPrim->xy2.xy = (C).xy;                                                 \
    gPrim->xy3.xy = (D).xy;                                                 \
    FILL(OTZ)

#define XFORM(k)                                                            \
    SetRotMatrix(&D_800BC6A0[D_800B3978[arg0->objBase + r->v[k].obj]->mtx / 100].m); \
    SetTransMatrix(&D_800BC6A0[D_800B3978[arg0->objBase + r->v[k].obj]->mtx / 100].m)
#define VTX(k) &D_800B3978[arg0->objBase + r->v[k].obj]->v[r->v[k].vtx]

void DrawSceneryModel(Model *arg0, int arg1, int arg2, int arg3) {
    int p;
    int flag;
    int ymax;
    int ymin;
    Pt *a;
    int *z;
    Face *r;
    int t;

    if (D_800B0A98 < 0) {
        ymax = 240;
        ymin = -D_800B0A98;
    } else {
        ymax = D_800B0A98;
        ymin = 0;
    }
    if (arg0->mode < 2) {
        ProjectModelVerts(arg0);
        if (arg0->mirror == 0) {
            z = SZ;
            r = arg0->faces;
            a = SXY;
            if (arg0->mode == 0) {
                while (r->c0.b.flag != 0) {
                    if ((NormalClip(a[0].xy, a[1].xy, a[0x60].xy) ^ D_800B0D14) > 0
                        || (NormalClip(a[1].xy, a[0x61].xy, a[0x60].xy) ^ D_800B0D14) > 0) {
                        if (ZOK(z[0]) && XOK(a[0], a[1], a[0x60], a[0x61]) && XOK2(a[0], a[1], a[0x60], a[0x61])
                            && YOK(a[0], a[1], a[0x60], a[0x61]) && YOK2(a[0], a[1], a[0x60], a[0x61])) {
                            DRAW4(a[0], a[1], a[0x60], a[0x61], (z[0] + z[1]) / 2)
                        }
                    }
                    a++;
                    z++;
                    r++;
                }
            } else {
                while (r->c0.b.flag != 0) {
                    if (ZOK(z[0]) && XOK(a[0], a[1], a[0x60], a[0x61]) && XOK2(a[0], a[1], a[0x60], a[0x61])
                        && YOK(a[0], a[1], a[0x60], a[0x61]) && YOK2(a[0], a[1], a[0x60], a[0x61])) {
                        DRAW4(a[0], a[1], a[0x60], a[0x61], (z[0] + z[1]) / 2)
                    }
                    a++;
                    z++;
                    r++;
                }
            }
        } else {
            z = SZ;
            r = arg0->faces;
            a = SXY;
            if (arg0->mode == 0) {
                while (r->c0.b.flag != 0) {
                    if ((NormalClip(a[1].xy, a[0].xy, a[0x61].xy) ^ D_800B0D14) > 0
                        || (NormalClip(a[0].xy, a[0x60].xy, a[0x61].xy) ^ D_800B0D14) > 0) {
                        if (ZOK(z[0]) && XOK(a[0], a[1], a[0x60], a[0x61]) && XOK2(a[0], a[1], a[0x60], a[0x61])
                            && YOK(a[0], a[1], a[0x60], a[0x61]) && YOK2(a[0], a[1], a[0x60], a[0x61])) {
                            DRAW4(a[1], a[0], a[0x61], a[0x60], (z[0] + z[1]) / 2)
                        }
                    }
                    a++;
                    z++;
                    r++;
                }
            } else {
                while (r->c0.b.flag != 0) {
                    if (ZOK(z[0]) && XOK(a[0], a[1], a[0x60], a[0x61]) && XOK2(a[0], a[1], a[0x60], a[0x61])
                        && YOK(a[0], a[1], a[0x60], a[0x61]) && YOK2(a[0], a[1], a[0x60], a[0x61])) {
                        DRAW4(a[1], a[0], a[0x61], a[0x60], (z[0] + z[1]) / 2)
                    }
                    a++;
                    z++;
                    r++;
                }
            }
        }
    } else {
        r = arg0->faces;
        z = SZ;
        a = SXY;
        while (r->c0.b.flag != 0) {
            XFORM(0);
            *z = RotTransPers(VTX(0), a, &p, &flag);
            a++;
            z++;
            r++;
        }
        z = SZ;
        r = arg0->faces;
        a = SXY + 0x10;
        while (r->c0.b.flag != 0) {
            XFORM(1);
            *z += RotTransPers(VTX(1), a, &p, &flag);
            a++;
            z++;
            r++;
        }
        z = SZ;
        r = arg0->faces;
        a = SXY + 0x20;
        while (r->c0.b.flag != 0) {
            XFORM(2);
            *z += RotTransPers(VTX(2), a, &p, &flag);
            a++;
            z++;
            r++;
        }
        z = SZ;
        r = arg0->faces;
        a = SXY;
        if (arg0->mode == 2) {
            while (r->c0.b.flag != 0) {
                XFORM(3);
                *z += RotTransPers(VTX(3), &gPrim->xy2, &p, &flag);
                if ((NormalClip(a[0].xy, a[0x10].xy, gPrim->xy2.xy) ^ D_800B0D14) > 0
                    || (NormalClip(a[0x10].xy, a[0x20].xy, gPrim->xy2.xy) ^ D_800B0D14) > 0) {
                    if (ZOK(z[0]) && XOK(a[0], a[0x10], gPrim->xy2, a[0x20]) && XOK2(a[0], a[0x10], gPrim->xy2, a[0x20])
                        && YOK(a[0], a[0x10], gPrim->xy2, a[0x20]) && YOK2(a[0], a[1], gPrim->xy2, a[0x20])) {
                        setlen(gPrim, 12);
                        setcode(gPrim, 0x3C);
                        gPrim->xy0.xy = a[0].xy;
                        gPrim->xy1.xy = a[0x10].xy;
                        gPrim->xy3.xy = a[0x20].xy;
                        FILL(z[0] / 2)
                    }
                }
                a++;
                z++;
                r++;
            }
        } else {
            while (r->c0.b.flag != 0) {
                XFORM(3);
                *z += RotTransPers(VTX(3), &gPrim->xy2, &p, &flag);
                if (XOK(a[0], a[0x10], gPrim->xy2, a[0x20]) && XOK2(a[0], a[0x10], gPrim->xy2, a[0x20])
                    && YOK(a[0], a[0x10], gPrim->xy2, a[0x20]) && YOK2(a[0], a[1], gPrim->xy2, a[0x20])) {
                    if (ZOK(z[0])) {
                        setlen(gPrim, 12);
                        setcode(gPrim, 0x3C);
                        gPrim->xy0.xy = a[0].xy;
                        gPrim->xy1.xy = a[0x10].xy;
                        gPrim->xy3.xy = a[0x20].xy;
                        FILL(z[0] / 2)
                    }
                }
                a++;
                z++;
                r++;
            }
        }
    }
}
