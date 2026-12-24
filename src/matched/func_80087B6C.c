#include "common.h"
/* CalcVehiclePartHeights - for each of the 48 objects not done yet: stores the position of every part
 * (GetModelPartPos fills D_800E3DC0) and its height above ground (at least 0x20), then marks it done. */
typedef struct { int x, y, z; } P3;
typedef struct {
    u8 pad00[0x18];
    short f18, f1A, f1C;
    short pad1E[2];
    short f22;
    u8 pad24[8];
} Part;
typedef struct {
    Part parts[7];
    u8 pad134[0x15C - 0x134];
    u8 count;
    u8 pad15D[0x174 - 0x15D];
} Obj;
typedef struct { u8 pad[3]; u8 flags; } Flag4;
extern Obj gVehicleTable[];
extern u8 D_800D1560[];
extern Flag4 gVehicleInfo[];
extern P3 D_800E3DC0;
extern void GetModelPartPos(int, int);

void CalcVehiclePartHeights(void) {
    Obj *o;
    Part *p;
    short i, j;
    o = gVehicleTable;
    for (i = 0; i < 48; i++, o++) {
        if (D_800D1560[i] == 0xFF)
            continue;
        if (gVehicleInfo[i].flags & 2)
            continue;
        for (j = 0; j < o->count; j++) {
            GetModelPartPos(D_800D1560[i], j);
            p = &o->parts[j];
            p->f18 = D_800E3DC0.x;
            p->f1A = D_800E3DC0.y;
            p->f1C = D_800E3DC0.z;
            p->f22 = (p->f1A < 0) ? -p->f1A : p->f1A;
            if (p->f22 < 0x20)
                p->f22 = 0x20;
        }
        gVehicleInfo[i].flags |= 2;
    }
}
