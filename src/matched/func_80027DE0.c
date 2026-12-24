/* verify-rodata: 0x80020B94 */
#include "common.h"
/* DrawObjectsLit - draws a list of `n` scene objects for one view, lit version (sibling of
 * DrawObjects, same structure): types 1/4 and 9/12 draw the first/second model with the course
 * light plus the part's light level and an LOD from D_800B0E3C, 3 a billboard, 2 and 10 sprites;
 * flag 0x80 forces fog distance 3000 for that object. */
typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { int vx, vy, vz, pad; } VECTOR;
typedef struct {
    int x, y, z;            /* 0x00 */
    short rx, ry, rz;       /* 0x0C */
    u8 f12, f13;            /* 0x12 */
    int mdl;                /* 0x14 */
    u8 f18, f19;            /* 0x18 */
    u8 pad1A[2];
    int mdl2;               /* 0x1C */
} Part;
typedef struct {
    u8 pad[0x14];
    Part *part;             /* 0x14 */
    int view[3];            /* 0x18 */
    u8 pad24[2];
    u8 cnt[3];              /* 0x26 */
} Inst;
typedef struct {
    u8 pad[0xE];
    u8 type;                /* 0x0E */
    u8 grp;                 /* 0x0F */
    Inst *inst;             /* 0x10 */
} Obj;
typedef struct {
    u8 pad[0x10];
    int x, y, z;            /* 0x10 */
    int fog;                /* 0x1C */
    MATRIX m;               /* 0x20 */
    MATRIX m2;              /* 0x40 */
    MATRIX m3;              /* 0x60 */
} Cam;
typedef struct { short a, b, c, d; u8 pad[0x2C]; } Clip;
int D_800B0B58;
SVECTOR D_800B0BA0;
int D_800B0C24;
int D_800B0CB8;
int D_800B0CCC;
int gDrawDistance;
u32 D_800B0E3C;
int D_800B0E14;
typedef struct { u8 pad[5]; u8 light; u8 pad6[6]; } Course;
extern Course D_800ACB3A[];
extern int gCourse;
extern s8 gViewIndex[];
extern short D_800B0F0A;
extern int D_800A87C4[];
extern MATRIX D_800BBA00[];
extern Clip D_800BBC3C[];
extern void func_800122AC(int, int, int, int);
extern void func_80010658(int, int, int);
extern void func_80010B74(Inst *);
extern void func_800109A8(MATRIX *, Inst *);
extern void func_80010C44(void);
extern void func_80010C70(MATRIX *);
extern void SetRotMatrix(MATRIX *);
extern void func_800107DC(u8 *, MATRIX *);
extern int func_80012390(int, int, int, int *);
extern void func_8001F54C(short *, MATRIX *);
extern void MulMatrix0(MATRIX *, MATRIX *, MATRIX *);
extern int DrawGroundModel(int, MATRIX *, VECTOR *, int, int);
extern int DrawModelGT4Ofs(int, MATRIX *, VECTOR *, int, int);
#define CAMVEC(v, p, cam)                                                                          \
    v.vx = ((p->x - cam->x) * cam->m.m[0][0] + (p->y - cam->y) * cam->m.m[0][1] +                 \
            (p->z - cam->z) * cam->m.m[0][2]) / 4096;                                              \
    v.vy = ((p->x - cam->x) * cam->m.m[1][0] + (p->y - cam->y) * cam->m.m[1][1] +                 \
            (p->z - cam->z) * cam->m.m[1][2]) / 4096;                                              \
    v.vz = ((p->x - cam->x) * cam->m.m[2][0] + (p->y - cam->y) * cam->m.m[2][1] +                 \
            (p->z - cam->z) * cam->m.m[2][2]) / 4096

#define DONE(r)                                                                                    \
    if ((r) != 0 && ((par + (int)o) & mask) == 0)                                                  \
        in->cnt[gViewIndex[0]] = mask >> 2;                                                        \
    else                                                                                           \
        in->cnt[gViewIndex[0]] = 0

#define LIGHT(k) (D_800ACB3A[gCourse].light + D_800A87C4[(k) & 0xF])
#define LOD(k) (D_800B0E3C * ((k) & 0xF8) / 120)

void DrawObjectsLit(Obj **list, int n, int unused, int mode) {
    VECTOR v;
    Cam *cam;
    Obj *o;
    Inst *in;
    Part *p;
    int grp;
    int mask, i, save, par, skip;

    cam = (Cam *)0x1F800374;
    grp = -1;
    skip = D_800B0CCC;
    mask = 4;
    par = D_800B0E14;
    v.pad = -0x127;
    save = gDrawDistance;
    for (i = 0; i < n; i++) {
        o = list[i];
        if (o->grp != grp) {
            grp = o->grp;
            if (D_800B0CB8 == 1) {
                mask = 0xC;
                if (grp != D_800B0C24) {
                    skip = 0;
                } else {
                    mask = 4;
                    skip = D_800B0CCC;
                }
                if ((mode == 1 && grp != D_800B0C24) || (mode == 0 && grp == D_800B0C24)) {
                    func_800122AC(D_800BBC3C[grp].a, D_800BBC3C[grp].c, D_800BBC3C[grp].b, D_800BBC3C[grp].d);
                } else {
                    grp = -1;
                    continue;
                }
            }
        }
        in = o->inst;
        if (in->view[gViewIndex[0]] == 0)
            continue;
        if (in->cnt[gViewIndex[0]] != 0 && skip == 0) {
            in->cnt[gViewIndex[0]]--;
            continue;
        }
        D_800B0B58 = in->view[gViewIndex[0]];
        p = in->part;
        if (o->type & 0x80)
            gDrawDistance = 0xBB8;
        switch (o->type & 0xFF6F) {
        case 1:
        case 4:
        case 0x41:
        case 0x44:
            func_80010658(p->x - cam->x, p->y - cam->y, p->z - cam->z);
            if (*(int *)&p->rx != 0 || p->rz != 0) {
                if ((p->f13 & 7) == 0)
                    func_80010B74(in);
                else
                    func_800109A8(&D_800BBA00[p->f13 & 7], in);
            } else {
                if ((p->f13 & 7) == 0)
                    func_80010C44();
                else
                    func_80010C70(&D_800BBA00[p->f13 & 7]);
            }
            DONE(func_80012390(p->mdl, LOD(p->f13), LIGHT(p->f12), &cam->x));
            break;
        case 9:
        case 0xC:
        case 0x49:
        case 0x4C:
            func_80010658(p->x - cam->x, p->y - cam->y, p->z - cam->z);
            if (*(int *)&p->rx != 0 || p->rz != 0) {
                if ((p->f19 & 7) == 0)
                    func_80010B74(in);
                else
                    func_800109A8(&D_800BBA00[p->f19 & 7], in);
            } else {
                if ((p->f19 & 7) == 0)
                    func_800107DC(&p->f12, &cam->m);
                else
                    func_800107DC(&p->f12, &D_800BBA00[p->f19 & 7]);
            }
            DONE(func_80012390(p->mdl2, LOD(p->f19), LIGHT(p->f18), &cam->x));
            break;
        case 3:
        case 0x43:
            D_800B0BA0.vx = p->rx;
            D_800B0BA0.vy = p->ry;
            D_800B0BA0.vz = p->rz;
            func_8001F54C(&D_800B0BA0.vx, &cam->m2);
            MulMatrix0(&cam->m, &cam->m2, &cam->m2);
            D_800B0BA0.vx = 0;
            D_800B0BA0.vz = 0;
            D_800B0BA0.vy = -D_800B0F0A;
            func_8001F54C(&D_800B0BA0.vx, &cam->m3);
            MulMatrix0(&cam->m, &cam->m3, &cam->m3);
            cam->m3.m[0][2] = 0;
            cam->m3.m[1][2] = 0;
            cam->m3.m[2][2] = 0;
            SetRotMatrix(&cam->m3);
            CAMVEC(v, p, cam);
            DONE(DrawGroundModel(p->mdl, &cam->m2, &v, LIGHT(p->f12), LOD(p->f13)));
            break;
        case 2:
        case 0x42:
            D_800B0BA0.vx = p->rx;
            D_800B0BA0.vy = p->ry;
            D_800B0BA0.vz = p->rz;
            func_8001F54C(&D_800B0BA0.vx, &cam->m2);
            MulMatrix0(&cam->m, &cam->m2, &cam->m2);
            cam->m3.m[0][0] = 0x1999;
            cam->m3.m[0][1] = 0;
            cam->m3.m[0][2] = 0;
            cam->m3.m[1][0] = 0;
            cam->m3.m[1][1] = 0x1000;
            cam->m3.m[1][2] = 0;
            cam->m3.m[2][0] = 0;
            cam->m3.m[2][1] = 0;
            cam->m3.m[2][2] = 0;
            SetRotMatrix(&cam->m3);
            CAMVEC(v, p, cam);
            DONE(DrawModelGT4Ofs(p->mdl, &cam->m2, &v, 0x1000, LIGHT(p->f12)));
            break;
        case 10:
        case 0x4A:
            D_800B0BA0.vx = p->rx;
            D_800B0BA0.vy = p->ry;
            D_800B0BA0.vz = p->rz;
            func_8001F54C(&D_800B0BA0.vx, &cam->m2);
            MulMatrix0(&cam->m, &cam->m2, &cam->m2);
            cam->m3.m[0][0] = (*(short *)&p->f12 << 9) / 320;
            cam->m3.m[0][1] = 0;
            cam->m3.m[0][2] = 0;
            cam->m3.m[1][0] = 0;
            cam->m3.m[1][1] = *(u16 *)&p->mdl;
            cam->m3.m[1][2] = 0;
            cam->m3.m[2][0] = 0;
            cam->m3.m[2][1] = 0;
            cam->m3.m[2][2] = 0;
            SetRotMatrix(&cam->m3);
            CAMVEC(v, p, cam);
            DONE(DrawModelGT4Ofs(p->mdl2, &cam->m2, &v, *(short *)((u8 *)p + 0x16), LIGHT(p->f18)));
            break;
        }
        gDrawDistance = save;
    }
}
