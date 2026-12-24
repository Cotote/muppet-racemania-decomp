#include "names.h"
typedef struct { int x, y, z; } Vec3;
typedef struct { char pad[0x14]; Vec3 *pos; } Sub;
typedef struct { int x, y, z; char pad0C[2]; signed char fE; char padF; Sub *sub; } Obj;
typedef struct { int count; Obj *obj[1]; } ObjList;
typedef struct { char pad[0x12]; unsigned short f12; char pad14[8]; } Info;
Info *D_800B0C1C;
ObjList *gObjects;

/* moves object i (and its attached part) so the part sits at x, y, z */
void MoveObjectTo(int i, int x, int y, int z) {
    Vec3 *p;

    if (gObjects->obj[i] != 0 && gObjects->count >= i && i >= 0) {
        gObjects->obj[i]->fE = D_800B0C1C[i].f12;
        p = gObjects->obj[i]->sub->pos;
        gObjects->obj[i]->x += x - p->x;
        gObjects->obj[i]->y += y - p->y;
        gObjects->obj[i]->z += z - p->z;
        p->x = x;
        p->y = y;
        p->z = z;
    }
}

/* moves object i (and its attached part) by dx, dy, dz */
void MoveObjectBy(int i, int dx, int dy, int dz) {
    Vec3 *p;

    if (gObjects->obj[i] != 0 && gObjects->count >= i && i >= 0) {
        gObjects->obj[i]->fE = D_800B0C1C[i].f12;
        p = gObjects->obj[i]->sub->pos;
        gObjects->obj[i]->x += dx;
        gObjects->obj[i]->y += dy;
        gObjects->obj[i]->z += dz;
        p->x += dx;
        p->y += dy;
        p->z += dz;
    }
}
