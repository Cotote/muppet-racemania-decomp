#include "names.h"
typedef struct {
    char pad0[0x354];
    int flags;
    char pad358[0x3A0 - 0x358];
    int x;
    char pad3A4[0x3B8 - 0x3A4];
    int z;
    char pad3BC[0x450 - 0x3BC];
    short sx;
    short sz;
} Obj;
extern int gTicks;

void EaseRacerTilt(Obj *o) {
    short n;

    if (!(o->flags & 1)) {
        n = gTicks;
        do {
            o->sx += (o->x / 64 - o->sx) / 4;
            o->sz += (o->z / 64 - o->sz) / 4;
        } while (--n > 0);
    }
}
