#include "common.h"
/* PosePickups - poses the pickup objects (model slots from 0x20 on): for each active one sets its
 * rotation (record angles + the shared spin D_800B0CB0), its scale from the pickup's brightness, and
 * its matrix = the shared spin matrix with the columns scaled. */
typedef struct { short vx, vy, vz; } SV3;
typedef struct { u8 pad[0xC]; SV3 rot; short sx, sy, sz; } Xform;
typedef struct { short m[3][3]; short pad; Xform *x; } Mtx;
typedef struct { u8 pad[0xE]; s8 frame; u8 padF; Mtx *m; } Obj;
typedef struct { int n; Obj *objs[1]; } ObjList;
typedef struct { u8 pad[0xC]; short sx, sy, sz; u16 frame; short rx, ry, rz; short pad1A; } Rec;
typedef struct { u8 pad[0x16]; short bright; u8 pad18[8]; } Pickup;
ObjList *gObjects;
Rec *D_800B0C1C;
extern s8 D_800B0A58, D_800B0B98, D_800B0EBC;
extern SV3 D_800B0CB0;
extern Pickup gPickups[];
extern void func_8001F54C(SV3 *, void *);

void PosePickups(void) {
    Mtx rot;
    short i;
    short k;
    Mtx *m;
    Xform *x;
    int s;

    func_8001F54C(&D_800B0CB0, &rot);
    k = 0x20;
    for (i = 0; i < D_800B0EBC + D_800B0B98 + D_800B0A58; i++) {
        if (i < D_800B0EBC || i >= D_800B0EBC + D_800B0B98) {
            if (gObjects->objs[k] != 0) {
                m = gObjects->objs[k]->m;
                x = m->x;
                x->rot.vx = D_800B0C1C[k].rx + D_800B0CB0.vx;
                x->rot.vy = D_800B0C1C[k].ry + D_800B0CB0.vy;
                x->rot.vz = D_800B0C1C[k].rz + D_800B0CB0.vz;
                s = gPickups[i + 0x30].bright;
                x->sx = x->sy = x->sz = s << 5;
                m->m[0][0] = rot.m[0][0] * x->sx / 4096;
                m->m[1][0] = rot.m[1][0] * x->sx / 4096;
                m->m[2][0] = rot.m[2][0] * x->sx / 4096;
                m->m[0][1] = rot.m[0][1] * x->sy / 4096;
                m->m[1][1] = rot.m[1][1] * x->sy / 4096;
                m->m[2][1] = rot.m[2][1] * x->sy / 4096;
                m->m[0][2] = rot.m[0][2] * x->sz / 4096;
                m->m[1][2] = rot.m[1][2] * x->sz / 4096;
                m->m[2][2] = rot.m[2][2] * x->sz / 4096;
            }
            k++;
        }
    }
}
