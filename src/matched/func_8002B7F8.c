#include "common.h"
/* DrawModelGT4Ofs - sibling of DrawModelGT4: draws a model as POLY_GT4 quads with an OT depth offset and optional fixed CLUT. */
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
void func_800122D8(int *, int *, int *, int *);
void func_80010558(void *, int);
void func_800105EC(int, int, int, void *);
void TransMatrix(void *, void *);
void SetTransMatrix(void *);
int RotAverage4(int *, int *, int *, int *, int *, int *, int *, int *, int *, int *);
void func_80010548(void);

#define P ((POLY_GT4 *)gPrimPtr)

int DrawModelGT4Ofs(int *model, int *obj, int arg2, int scale, int ofs) {
    char m[16];
    int minx, maxx, miny, maxy;
    int p, flag;
    int ret;
    int *sxy = (int *)0x1F800200;
    Grp *g;
    int n, cnt, z;
    int *q;
    Face *f;

    func_800122D8(&minx, &maxx, &miny, &maxy);
    ret = 1;
    g = (Grp *)(model + 1);
    n = model[0];
    model = (int *)(g + n);
    func_80010558(obj, arg2);
    if (n > 0) {
        do {
            func_800105EC(g->a, g->b, g->c, m);
            cnt = *model;
            f = (Face *)(model + 1);
            if (cnt > 0) {
                do {
                    if (gPrimPtr + sizeof(POLY_GT4) < gPrimEnd) {
                        TransMatrix(obj, m);
                        obj[7] += f->scale * scale / 4096;
                        SetTransMatrix(obj);
                        z = RotAverage4(&f->v[0], &f->v[1], &f->v[2], &f->v[3], &sxy[0], &sxy[1], &sxy[2], &sxy[3], &p, &flag);
                        if (z > 0 && z < gDrawDistance + ofs * 4
                            && !(maxx < (short)sxy[0] && maxx < ((short *)sxy)[2] && maxx < ((short *)sxy)[4] && maxx < ((short *)sxy)[6])
                            && !((short)sxy[0] < minx && ((short *)sxy)[2] < minx && ((short *)sxy)[4] < minx && ((short *)sxy)[6] < minx)
                            && !(maxy < ((short *)sxy)[1] && maxy < ((short *)sxy)[3] && maxy < ((short *)sxy)[5] && maxy < ((short *)sxy)[7])
                            && !(((short *)sxy)[1] < miny && ((short *)sxy)[3] < miny && ((short *)sxy)[5] < miny && ((short *)sxy)[7] < miny)) {
                            *(int *)&P->x0 = sxy[0];
                            *(int *)&P->x1 = sxy[1];
                            *(int *)&P->x3 = sxy[2];
                            *(int *)&P->x2 = sxy[3];
                            *(int *)&P->r0 = f->col[0];
                            *(int *)&P->r1 = f->col[1];
                            *(int *)&P->r3 = f->col[2];
                            *(int *)&P->r2 = f->col[3];
                            *(u16 *)&P->u0 = f->uv[0];
                            *(u16 *)&P->u1 = f->uv[1];
                            *(u16 *)&P->u3 = f->uv[2];
                            *(u16 *)&P->u2 = f->uv[3];
                            setPolyGT4(P);
                            P->tpage = gTextures[f->flags & 0x1F].tpage + (f->flags & 0x60);
                            ret = 0;
                            if (gTextures[f->flags & 0x1F].f8 == 0)
                                P->clut = gTextures[f->flags & 0x1F].clut + (P->u0 >> 6) + ((P->v0 & 0xC0) >> 4);
                            else
                                P->clut = gTextures[f->flags & 0x1F].clut;
                            if ((f->flags & 0x60) != 0x60) setSemiTrans(P, 1);
                            addPrim(D_800B0A70 + D_800B0CA8[(z + ofs) * 2] / 4, gPrimPtr);
                            gPrimPtr += sizeof(POLY_GT4);
                        }
                        f++;
                    }
                } while (--cnt > 0);
            }
            model = (int *)f;
            g++;
        } while (--n > 0);
    }
    func_80010548();
    return ret;
}
