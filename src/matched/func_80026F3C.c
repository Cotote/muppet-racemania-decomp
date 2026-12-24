#include "common.h"
/* DrawRacerBody - (sibling of DrawRacerModel) draws a racer's body model (parts gModelGroups[r->f4A5]->first..last of the model table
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
    int x, y, z;
    u8 pad0C[2];
    u8 pad0E[2];
    u8 pad10[2];
    short f12;              /* 0x012 */
    struct { int x, px, y, py, z, pz; short ox, oy, oz; u8 pad[0x2C - 0x1E]; } w[6]; /* 0x014 */
    u8 pad11C[0x170 - 0x11C];
    u8 n2, n1;              /* 0x170 */
    u8 pad172[0x180 - 0x172];
    short f180;             /* 0x180 */
    u8 pad182[0x18C - 0x182];
    Mat3 rot;               /* 0x18C */
    u8 pad19E[0x1AC - 0x19E];
    Mat3 rot1AC;            /* 0x1AC */
    u8 pad1BE[0x20C - 0x1BE];
    Mat3 wrot[1];           /* 0x20C */
    u8 pad21E[0x300 - 0x21E];
    int f300;               /* 0x300 */
    u8 pad304[0x348 - 0x304];
    int f348;               /* 0x348 */
    u8 pad34C[0x414 - 0x34C];
    short cr;               /* 0x414 */
    u8 pad416[2];
    short cg;               /* 0x418 */
    u8 pad41A[2];
    short cb;               /* 0x41C */
    u8 pad41E[0x46A - 0x41E];
    short ox, oy, oz;       /* 0x46A */
    u8 pad470[0x4A4 - 0x470];
    u8 model;               /* 0x4A4 */
    u8 pad4A5[0x4F1 - 0x4A5];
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
extern MATRIX D_800C3008;
extern void MulMatrix0(MATRIX *, MATRIX *, MATRIX *);
extern void func_80010504(MATRIX *, int *);
extern void func_800106C0(Part *, int *);
extern void func_80010DC8(MATRIX *, MATRIX *);
extern void func_800108B8(int *, MATRIX *, MATRIX *);
extern void func_80010A98(MATRIX *, MATRIX *);
extern void func_8001EC2C(Part *);
extern void func_8001F040(Part *, short, short, short);

void DrawRacerBody(Racer *r, short cs) {
    MATRIX saved;
    MATRIX id;
    int depth;
    int x;
    int y;
    int z;
    short k;
    short flat;
    short i;
    Part *p;
    Cam *cam;
    MATRIX *lm;

    if ((cs == 0 || (r->f12 & 1)) && r->model != 0xFF) {
        depth = gDrawDistance;
        gDrawDistance = 5000;
        if (cs == 0)
            *(Mat3 *)&id = D_800A87B0;
        cam = (Cam *)0x1F800374;
        x = r->x + r->ox;
        y = r->y + r->oy;
        z = r->z + r->oz;
        saved = *(MATRIX *)0x1F800394;
        D_800B0A98 = 0xF0;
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
                if (r->f4F1 == 8 && i >= r->f300)
                    continue;
                if (i == r->n1) {
                    *(Mat3 *)&cam->lm = r->rot1AC;
                    if (cs != 0) {
                        MulMatrix0(&D_800C3008, &cam->lm, &cam->lm);
                        func_80010504(&cam->lm, cam->lm.t);
                    } else {
                        MulMatrix0(&id, &cam->lm, &cam->lm);
                        func_80010504(&cam->lm, cam->lm.t);
                    }
                }
                if (i < r->n1)
                    *(int *)((char *)p + 4) = r->w[i].oy - r->f348 * (0x80 - r->f180) / 0x8000;
                if (i < r->n2)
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
                }
            }
        }
        cam->m = saved;
        gDrawDistance = depth;
    }
}
