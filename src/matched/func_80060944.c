#include "names.h"
typedef struct { int x, y, z; char pad[0x60]; } Obj6C;
typedef struct { int f0; short first; short end; } Group;
extern Obj6C gModelParts[];
extern Group *gModelGroups[];
typedef struct { int vx, vy, vz; } Vec3;
extern Vec3 D_800E3DC0;

void GetModelPartPos(short g, short k) {
    Group *grp;
    int i;
    Obj6C *o;

    D_800E3DC0.vx = 0;
    D_800E3DC0.vy = 0;
    D_800E3DC0.vz = 0;
    if (g != 0xFF) {
        grp = gModelGroups[g];
        i = grp->first + k;
        if (i < grp->end) {
            o = &gModelParts[i];
            D_800E3DC0.vx = -o->x;
            D_800E3DC0.vy = o->y;
            D_800E3DC0.vz = -o->z;
        }
    }
}
