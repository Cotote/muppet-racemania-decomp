#include "common.h"
/* DrawRacerModel - draws a racer's model (parts gModelGroups[r->f4A5]->first..last of the model table
 * gModelParts): sets up the local matrix from the racer's orientation (in camera space unless `flat`
 * world mode a1 == 0), gives the first two parts (the wheels) their own rotation, and draws each part
 * through the gouraud (func_8001F040 / DrawSceneryModel, tinted) or flat (func_8001EC2C / CountPacketPolys)
 * renderer while the primitive buffer has room. */
typedef struct { short m[3][3]; } Mat3;
typedef struct {
    int x, y, z;
    u8 pad0C[0x20 - 0xC];
    MATRIX m;               /* 0x20 */
    MATRIX lm;              /* 0x40 */
} Cam;
typedef struct {
    u8 pad00[0x18];
    int f18;                /* 0x18 */
    u8 pad1C[2];
    u8 f1E;                 /* 0x1E */
    u8 pad1F[0x24 - 0x1F];
    short nf;               /* 0x24 */
    u8 pad26[0x36 - 0x26];
    s8 type;                /* 0x36 */
    u8 pad37;
    MATRIX m;               /* 0x38 */
    Mat3 rot;               /* 0x58 */
    u8 pad6A[2];
} Part;
typedef struct { short f0, f2, first, last; } Model;
typedef struct {
    u8 pad00[0x12];
    short f12;              /* 0x012 */
    u8 pad14[0x1CC - 0x14];
    Mat3 rot;               /* 0x1CC */
    u8 pad1DE[0x29C - 0x1DE];
    Mat3 wrot[2];           /* 0x29C */
    u8 pad2C0[0x304 - 0x2C0];
    int f304;               /* 0x304 */
    u8 pad308[0x330 - 0x308];
    int x;                  /* 0x330 */
    u8 pad334[4];
    int y;                  /* 0x338 */
    u8 pad33C[4];
    int z;                  /* 0x340 */
    u8 pad344[0x416 - 0x344];
    short cr;               /* 0x416 */
    u8 pad418[2];
    short cg;               /* 0x41A */
    u8 pad41C[2];
    short cb;               /* 0x41E */
    u8 pad420[0x4A5 - 0x420];
    u8 model;               /* 0x4A5 */
    u8 pad4A6[0x4F1 - 0x4A6];
    s8 f4F1;                /* 0x4F1 */
} Racer;
extern Mat3 D_800A87B0;
int gDrawDistance;
int D_800B0D14;
extern int D_800B0A98;
extern char *gPrimEnd;
extern char *gPrimPtr;
extern Part gModelParts[];
extern Model *gModelGroups[];
extern void MulMatrix0(MATRIX *, MATRIX *, MATRIX *);
extern void func_80010504(MATRIX *, int *);
extern void func_800106C0(Part *, int *);
extern void func_80010DC8(MATRIX *, MATRIX *);
extern void func_800108B8(int *, MATRIX *, MATRIX *);
extern void func_80010A98(MATRIX *, MATRIX *);
extern void func_8001EC2C(Part *);
extern void func_8001F040(Part *, short, short, short);
extern void CountPacketPolys(Part *);
extern void DrawSceneryModel(Part *, short, short, short);

void DrawRacerModel(Racer *r, short cs) {
    MATRIX saved;
    MATRIX id;
    int depth;
    int x, y, z;
    short flat;
    short k, i;
    Part *p;
    Cam *cam;
    MATRIX *lm;

    if ((cs == 0 || (r->f12 & 0x4000)) && r->model != 0xFF) {
        depth = gDrawDistance;
        gDrawDistance = 5000;
        if (cs == 0)
            *(Mat3 *)&id = D_800A87B0;
        x = r->x;
        y = r->y;
        z = r->z;
        saved = *(MATRIX *)0x1F800394;
        D_800B0A98 = 0xF0;
        cam = (Cam *)0x1F800374;
        if (gModelGroups[r->model]->f0 != 0) {
            if (r->f12 & 0x8000)
                D_800B0D14 = -1;
            else
                D_800B0D14 = 0;
            if (cs != 0) {
                cam->lm.t[0] = (((x - cam->x) >> 2) * cam->m.m[0][0] + ((y - cam->y) >> 2) * cam->m.m[0][1] +
                                ((z - cam->z) >> 2) * cam->m.m[0][2]) / 0x8000;
                cam->lm.t[1] = (((x - cam->x) >> 2) * cam->m.m[1][0] + ((y - cam->y) >> 2) * cam->m.m[1][1] +
                                ((z - cam->z) >> 2) * cam->m.m[1][2]) / 0x8000;
                cam->lm.t[2] = (((x - cam->x) >> 2) * cam->m.m[2][0] + ((y - cam->y) >> 2) * cam->m.m[2][1] +
                                ((z - cam->z) >> 2) * cam->m.m[2][2]) / 0x8000;
            } else {
                cam->lm.t[0] = x >> 5;
                cam->lm.t[1] = y >> 5;
                cam->lm.t[2] = z >> 5;
            }
            flat = 0;
            if (r->cr == 0x1000 && r->cg == 0x1000)
                flat = (r->cb == 0x1000) * 2;
            *(Mat3 *)&cam->lm = r->rot;
            lm = &cam->lm;
            MulMatrix0(cs != 0 ? &cam->m : &id, lm, lm);
            func_80010504(lm, cam->lm.t);
            i = 0;
            k = gModelGroups[r->model]->first;
            p = &gModelParts[k];
            for (; k < gModelGroups[r->model]->last; k++, i++, p++) {
                if (r->f4F1 == 8 && i >= r->f304)
                    continue;
                if (i < 2)
                    p->rot = r->wrot[i];
                else
                    p->rot = D_800A87B0;
                if (p->type == 1) {
                    func_800106C0(p, p->m.t);
                    cam->m = *(MATRIX *)&p->rot;
                    if (p->f1E == 1) {
                        func_80010DC8(&cam->m, &cam->m);
                        func_800108B8(&p->f18, &cam->m, &p->m);
                    } else {
                        func_80010A98(&cam->m, &p->m);
                    }
                    if (gPrimPtr + p->nf * 0x34 < gPrimEnd) {
                        if (flat)
                            func_8001EC2C(p);
                        else
                            func_8001F040(p, r->cr, r->cg, r->cb);
                    }
                } else if (p->type == 2) {
                    if (gPrimPtr + p->nf * 0x34 < gPrimEnd) {
                        if (flat)
                            CountPacketPolys(p);
                        else
                            DrawSceneryModel(p, r->cr, r->cg, r->cb);
                    }
                }
            }
        }
        cam->m = saved;
        gDrawDistance = depth;
    }
}
