#include "names.h"
/* GetSteerSteps - turns a racer's steering request into a step count: the target turn is amt << 12,
 * signed by the current steering direction (c->dir; when it is 0 a random byte picks the side). In the
 * race (gMode == 1) for a racer still in the field (f4D7 < gNumCameras, flag bit 0 clear) the
 * remaining yaw error (wrapped into -0x800..0x800) is added. c->dir becomes +-85 and c->steps is
 * |turn| / 85. `u` is the copy the original keeps of the turn; `d` is reused for the 85. */
typedef struct {
    char pad0[0xE];
    unsigned short yaw;
    char pad10[0x482 - 0x10];
    short dir;
    short steps;
    char pad486[0x48E - 0x486];
    unsigned short targetYaw;
    char pad490[0x496 - 0x490];
    unsigned short flags;
    char pad498[0x4D7 - 0x498];
    signed char f4D7;
} Car;
extern unsigned char *gRandomBytes;
extern short gMode;
extern short gNumCameras;

void GetSteerSteps(Car *c, short amt) {
    int t = amt << 12;
    short a;
    short d;
    short s;
    int v;
    short u;

    u = t;
    if (c->dir < 0) {
        a = u;
    } else if (c->dir > 0) {
        a = -t;
    } else if (*gRandomBytes++ < 0x80) {
        a = -t;
    } else {
        a = u;
    }
    if (gMode == 1 && c->f4D7 < gNumCameras && !(c->flags & 1)) {
        d = c->targetYaw - c->yaw;
        if (d > 0x800) {
            d -= 0x1000;
        } else if (d < -0x800) {
            d += 0x1000;
        }
        a += d;
    }
    s = a;
    d = 85;
    c->dir = d;
    if (s < 0) {
        c->dir = -85;
    }
    v = s >= 0 ? s : -s;
    {
        int k = 85;
        c->steps = v / k;
    }
}
