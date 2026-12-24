#include "names.h"
typedef struct { int x, y, z; } Vec3;
typedef struct { char pad[0x14]; Vec3 *pos; } Sub;
typedef struct { int x, y, z; char pad0C[4]; Sub *sub; } Obj;
typedef struct { int count; Obj *obj[1]; } ObjList;
typedef struct { int x, y, z; } Spot;
extern ObjList *gObjects;
extern short gMode;
extern short D_800DD6C0[];
extern Spot D_800DDD90[];

void InitBarrels(void) {
    short i;
    short k;
    Vec3 *p;

    if (gMode == 16) {
        for (i = 0; i < 20; i++) {
            D_800DD6C0[i] = 0;
            k = i * 2 + 0x68;
            if (gObjects->obj[k] != 0 && gObjects->count >= k) {
                p = gObjects->obj[k]->sub->pos;
                D_800DDD90[i].x = p->x << 5;
                D_800DDD90[i].y = 0;
                D_800DDD90[i].z = p->z << 5;
            }
        }
    }
}
