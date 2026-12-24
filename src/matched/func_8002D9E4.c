#include "common.h"
/* RotateObject - poses object `idx`: sets its frame byte and rotation (record angles + the given
 * offsets), builds the rotation matrix and scales its columns by the object's x/y/z scale. */
typedef struct { short vx, vy, vz; } SV3;
typedef struct { u8 pad[0xC]; SV3 rot; short sx, sy, sz; } Xform;
typedef struct { short m[3][3]; short pad; Xform *x; } Mtx;
typedef struct { u8 pad[0xE]; s8 frame; u8 padF; Mtx *m; } Obj;
typedef struct { int n; Obj *objs[1]; } ObjList;
typedef struct { u8 pad[0x12]; u16 frame; short rx, ry, rz; short pad1A; } Rec;
ObjList *gObjects;
Rec *D_800B0C1C;
extern void func_8001F54C(SV3 *, Mtx *);

void RotateObject(int idx, int rx, int ry, int rz) {
    Mtx *m;
    Xform *x;
    if (gObjects->objs[idx] != 0 && gObjects->n >= idx && idx >= 0) {
        gObjects->objs[idx]->frame = D_800B0C1C[idx].frame;
        m = gObjects->objs[idx]->m;
        x = m->x;
        x->rot.vx = D_800B0C1C[idx].rx + rx;
        x->rot.vy = D_800B0C1C[idx].ry + ry;
        x->rot.vz = D_800B0C1C[idx].rz + rz;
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
