#include "names.h"
typedef struct { int x, y, z; } Vec3;
typedef struct { int f0, f4, f8; Vec3 a, b, c; } Lift;
typedef struct { unsigned short count; short pad; Lift lifts[1]; } LiftList;
typedef struct { int pos, start, f8; short t1, t2, t3; signed char f12, f13; } LiftState;
int SquareRoot0(int);
extern signed char D_800B0E01;
extern LiftList *gLevelSections[]; /* table of level-section pointers (start address is a guess) */
extern LiftState D_800DD708[];

void InitLifts(void) {
    short i;
    Lift *l;
    int dx, dy, dz;
    unsigned short v;

    D_800B0E01 = 0;
    if (gLevelSections[26] != 0) {
        v = gLevelSections[26]->count;
        if ((v & 3) == 0 && v >= 4) {
            D_800B0E01 = v >> 2;
            if (D_800B0E01 > 16) {
                D_800B0E01 = 16;
            }
            l = gLevelSections[26]->lifts;
            for (i = 0; i < D_800B0E01; i++, l++) {
                D_800DD708[i].start = l->f4;
                D_800DD708[i].f8 = l->a.y;
                dx = l->b.x - l->a.x;
                dy = l->b.y - l->a.y;
                dz = l->b.z - l->a.z;
                D_800DD708[i].t1 = SquareRoot0(dx * dx + dy * dy + dz * dz) * 60 / 50;
                dx = l->c.x - l->b.x;
                dy = l->c.y - l->b.y;
                dz = l->c.z - l->b.z;
                D_800DD708[i].t2 = SquareRoot0(dx * dx + dy * dy + dz * dz) * 60 / 50;
                D_800DD708[i].f12 = 0;
                D_800DD708[i].f13 = 0;
                D_800DD708[i].pos = D_800DD708[i].start;
                D_800DD708[i].t3 = D_800DD708[i].t1;
            }
        }
    }
}
