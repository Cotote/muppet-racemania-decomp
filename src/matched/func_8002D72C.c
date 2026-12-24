#include "common.h"
/* ScaleObject - scales object `idx`: sets its frame byte (5 = hidden when all three scales are 0),
 * stores record scale * given scale (4096 = 1.0), rebuilds the rotation matrix and scales its columns. */
typedef struct { short vx, vy, vz; } SV3;
typedef struct { u8 pad[0xC]; SV3 rot; short sx, sy, sz; } Xform;
typedef struct { short m[3][3]; short pad; Xform *x; } Mtx;
typedef struct { u8 pad[0xE]; s8 frame; u8 padF; Mtx *m; } Obj;
typedef struct { int n; Obj *objs[1]; } ObjList;
typedef struct { u8 pad[0xC]; short sx, sy, sz; u16 frame; short rx, ry, rz; short pad1A; } Rec;
ObjList *gObjects;
Rec *D_800B0C1C;
extern void func_8001F54C(SV3 *, Mtx *);

void ScaleObject(int idx, int sx, int sy, int sz) {
    Mtx *m;
    Xform *x;
    if (gObjects->objs[idx] != 0 && gObjects->n >= idx && idx >= 0) {
        gObjects->objs[idx]->frame = D_800B0C1C[idx].frame;
        if (sx == 0 && sy == 0 && sz == 0)
            gObjects->objs[idx]->frame = 5;
        m = gObjects->objs[idx]->m;
        x = m->x;
        x->sx = D_800B0C1C[idx].sx * sx / 4096;
        x->sy = D_800B0C1C[idx].sy * sy / 4096;
        x->sz = D_800B0C1C[idx].sz * sz / 4096;
        func_8001F54C(&x->rot, m);
        m->m[0][0] = m->m[0][0] * x->sx / 4096;
        m->m[1][0] = m->m[1][0] * x->sx / 4096;
        m->m[2][0] = m->m[2][0] * x->sx / 4096;
        m->m[0][1] = m->m[0][1] * x->sy / 4096;
        m->m[1][1] = m->m[1][1] * x->sy / 4096;
        m->m[2][1] = m->m[2][1] * x->sy / 4096;
        m->m[0][2] = m->m[0][2] * x->sz / 4096;
        m->m[1][2] = m->m[1][2] * x->sz / 4096;
        m->m[2][2] = m->m[2][2] * x->sz / 4096;
    }
}
