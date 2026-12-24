#include "common.h"
/* DrawGroundModel - sibling of DrawModelGT4Ofs for subdivided ground: draws the model's faces as POLY_GT4.
 * Visible faces closer than `far` are subdivided (Subdiv = an inline copy of SubdivideFace) at level
 * 3, 2 or 1 by distance and free packet space, picking the winding by NormalClip; farther faces are
 * drawn as one quad. Stops when the packet buffer is full. Returns 1 when nothing was visible. */
#include "libgpu.h"
typedef struct { short vx, vy, vz, pad; } SVECTOR;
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
typedef struct { int a, b, c; } Grp;
typedef struct {
    int v[4];
    short scale;
    u16 flags;
    u16 uv[4];
    int col[4];
} Face;
typedef struct { u16 tpage; u16 clut; char pad[4]; short f8; char pad2[6]; } TexInfo;
int gDrawDistance;
extern int *D_800B0A70;
extern short *D_800B0CA8;
extern char *gPrimEnd;
extern char *gPrimPtr;
extern TexInfo gTextures[];
extern int D_800E3A40[];
void func_800122D8(int *, int *, int *, int *);
void func_80010558(void *, int);
void func_8001068C(int, int, int);
int NormalClip(int, int, int);
int RotAverage4(int *, int *, int *, int *, int *, int *, int *, int *, int *, int *);
void func_80010548(void);
char *DivideGT4(void *, void *, void *, void *, void *, void *, void *, void *, void *, void *, void *,
                    void *, char *, int, int *);

#define setPolyGT4(p) setlen(p, 12), setcode(p, 0x3C)
#define P ((POLY_GT4 *)gPrimPtr)

static inline void Subdiv(int z, POLY_GT4 *g, SVECTOR *sv, int arg3) {
    int w[3];

    D_800E3A40[0] = arg3;
    w[0] = (g->rgb2 & 0xFFFFFF) + (g->code << 24);
    w[1] = g->uv2 + (g->clut << 16);
    w[2] = *(u16 *)&g->u0 + (g->tpage << 16);
    gPrimPtr = DivideGT4(&sv[3], &sv[0], &sv[2], &sv[1], &w[1], &w[2], &g->u3, &g->u1, &w[0], &g->r0, &g->r3,
                               &g->r1, gPrimPtr, z, D_800E3A40);
}

int DrawGroundModel(int *model, int *obj, int arg2, int ofs, int far) {
    int minx, maxx, miny, maxy;
    int p, flag;
    int n;
    int ret;
    Grp *g;
    int cnt;
    Face *f;
    int *sxy = (int *)0x1F800200;
    int z;

    func_800122D8(&minx, &maxx, &miny, &maxy);
    g = (Grp *)(model + 1);
    ret = 1;
    n = model[0];
    model = (int *)(g + n);
    func_80010558(obj, arg2);
    if (n > 0) {
        do {
            func_8001068C(g->a, g->b, g->c);
            cnt = *model;
            f = (Face *)(model + 1);
            if (cnt > 0) {
                do {
                    z = RotAverage4(&f->v[0], &f->v[1], &f->v[2], &f->v[3], &sxy[0], &sxy[1], &sxy[2], &sxy[3], &p, &flag);
                    if (z >= -0x3F && z < gDrawDistance + ofs * 4
                        && !(maxx < (short)sxy[0] && maxx < ((short *)sxy)[2] && maxx < ((short *)sxy)[4] && maxx < ((short *)sxy)[6])
                        && !((short)sxy[0] < minx && ((short *)sxy)[2] < minx && ((short *)sxy)[4] < minx && ((short *)sxy)[6] < minx)
                        && !(maxy < ((short *)sxy)[1] && maxy < ((short *)sxy)[3] && maxy < ((short *)sxy)[5] && maxy < ((short *)sxy)[7])
                        && !(((short *)sxy)[1] < miny && ((short *)sxy)[3] < miny && ((short *)sxy)[5] < miny && ((short *)sxy)[7] < miny)) {
                        ret = 0;
                        if (z < far && gPrimPtr + 0x1380 < gPrimEnd) {
                            if (z < 0)
                                z = 0;
                            if (NormalClip(sxy[3], sxy[0], sxy[2]) > 0) {
                                *(int *)&P->r0 = f->col[0];
                                *(int *)&P->r1 = f->col[1];
                                *(int *)&P->r3 = f->col[2];
                                *(int *)&P->rgb2 = f->col[3];
                                *(u16 *)&P->u0 = f->uv[0];
                                *(u16 *)&P->u1 = f->uv[1];
                                *(u16 *)&P->u3 = f->uv[2];
                                P->uv2 = f->uv[3];
                                P->tpage = gTextures[f->flags & 0x1F].tpage + (f->flags & 0x60);
                                if (gTextures[f->flags & 0x1F].f8 == 0)
                                    P->clut = gTextures[f->flags & 0x1F].clut + (P->u0 >> 6) + ((P->v0 & 0xC0) >> 4);
                                else
                                    P->clut = gTextures[f->flags & 0x1F].clut;
                                setPolyGT4(P);
                                if ((f->flags & 0x60) != 0x60) setSemiTrans(P, 1);
                                if (z < 0)
                                    z = 0;
                                ((SVECTOR *)sxy)[0] = *(SVECTOR *)&f->v[0];
                                ((SVECTOR *)sxy)[1] = *(SVECTOR *)&f->v[1];
                                ((SVECTOR *)sxy)[2] = *(SVECTOR *)&f->v[2];
                                ((SVECTOR *)sxy)[3] = *(SVECTOR *)&f->v[3];
                            } else {
                                *(int *)&P->r0 = f->col[2];
                                *(int *)&P->r1 = f->col[3];
                                *(int *)&P->r3 = f->col[0];
                                *(int *)&P->rgb2 = f->col[1];
                                *(u16 *)&P->u0 = f->uv[2];
                                *(u16 *)&P->u1 = f->uv[3];
                                *(u16 *)&P->u3 = f->uv[0];
                                P->uv2 = f->uv[1];
                                P->tpage = gTextures[f->flags & 0x1F].tpage + (f->flags & 0x60);
                                P->clut = gTextures[f->flags & 0x1F].clut + (P->u0 >> 6) + ((P->v0 & 0xC0) >> 4);
                                setPolyGT4(P);
                                if ((f->flags & 0x60) != 0x60) setSemiTrans(P, 1);
                                if (z < 0)
                                    z = 0;
                                ((SVECTOR *)sxy)[0] = *(SVECTOR *)&f->v[2];
                                ((SVECTOR *)sxy)[1] = *(SVECTOR *)&f->v[3];
                                ((SVECTOR *)sxy)[2] = *(SVECTOR *)&f->v[0];
                                ((SVECTOR *)sxy)[3] = *(SVECTOR *)&f->v[1];
                            }
                            if (z < far / 16 && gPrimPtr + 0x3400 < gPrimEnd)
                                Subdiv((int)(D_800B0A70 + D_800B0CA8[(z + ofs) * 2] / 4), P, (SVECTOR *)sxy, 3);
                            else if (z < far / 4 && gPrimPtr + 0x2700 < gPrimEnd)
                                Subdiv((int)(D_800B0A70 + D_800B0CA8[(z + ofs) * 2] / 4), P, (SVECTOR *)sxy, 2);
                            else
                                Subdiv((int)(D_800B0A70 + D_800B0CA8[(z + ofs) * 2] / 4), P, (SVECTOR *)sxy, 1);
                        } else if (gPrimPtr + sizeof(POLY_GT4) < gPrimEnd && z >= 0) {
                            *(int *)&P->r0 = f->col[0];
                            *(int *)&P->r1 = f->col[1];
                            *(int *)&P->r3 = f->col[2];
                            *(int *)&P->rgb2 = f->col[3];
                            *(u16 *)&P->u0 = f->uv[0];
                            *(u16 *)&P->u1 = f->uv[1];
                            *(u16 *)&P->u3 = f->uv[2];
                            P->uv2 = f->uv[3];
                            P->tpage = gTextures[f->flags & 0x1F].tpage + (f->flags & 0x60);
                            if (gTextures[f->flags & 0x1F].f8 == 0)
                                P->clut = gTextures[f->flags & 0x1F].clut + (P->u0 >> 6) + ((P->v0 & 0xC0) >> 4);
                            else
                                P->clut = gTextures[f->flags & 0x1F].clut;
                            setPolyGT4(P);
                            if ((f->flags & 0x60) != 0x60) setSemiTrans(P, 1);
                            *(int *)&P->x0 = sxy[0];
                            *(int *)&P->x1 = sxy[1];
                            *(int *)&P->x3 = sxy[2];
                            *(int *)&P->x2 = sxy[3];
                            addPrim(D_800B0A70 + D_800B0CA8[(z + ofs) * 2] / 4, gPrimPtr);
                            gPrimPtr += sizeof(POLY_GT4);
                        } else {
                            goto out;
                        }
                    }
                    f++;
                } while (--cnt > 0);
            }
            model = (int *)f;
            g++;
        } while (--n > 0);
    }
out:
    func_80010548();
    return ret;
}
