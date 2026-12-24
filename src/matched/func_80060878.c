#include "names.h"
typedef struct {
    char pad0[0x414];
    short cur[3][2];
    short prev[3][2];
    short dest[3][2];
    char pad438[0x4A6 - 0x438];
    char f4A6;
    char f4A7;
} Obj;

void SetTweenTarget(Obj *o, short x0, short y0, short z0, short x1, short y1, short z1, short flag) {
    if (x0 != -1 && y0 != -1 && z0 != -1) {
        o->dest[0][0] = x0;
        o->dest[1][0] = y0;
        o->dest[2][0] = z0;
        o->prev[0][0] = o->cur[0][0];
        o->prev[1][0] = o->cur[1][0];
        o->prev[2][0] = o->cur[2][0];
    }
    if (x1 != -1 && y1 != -1 && z1 != -1) {
        o->dest[0][1] = x1;
        o->dest[1][1] = y1;
        o->dest[2][1] = z1;
        o->prev[0][1] = o->cur[0][1];
        o->prev[1][1] = o->cur[1][1];
        o->prev[2][1] = o->cur[2][1];
    }
    o->f4A6 = 0;
    o->f4A7 = flag;
}
