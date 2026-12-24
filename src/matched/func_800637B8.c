#include "names.h"
/* InitPlatforms - moving-platform setup from level section 16: for each 5-point platform path stores the
 * lengths d0/d1 and the wait/move times (distance * 60 / 50, 0 if shorter than 25) and switches it on.
 * Note: the distance macro goes through dx/dy/dz variables (gives the original's register use). */
typedef struct { int x, y, z; } Vec3;
typedef struct { Vec3 p[5]; } Plat;
typedef struct { unsigned short count; short pad; Plat plats[1]; } PlatList;
typedef struct { short wait, move, d1, d0; signed char on; char pad[3]; } PlatState;
int SquareRoot0(int);
signed char D_800B0C58;
extern PlatState D_800D19C0[];
extern PlatList *gLevelSections[]; /* table of level-section pointers (start address is a guess) */

#define DIST(a, b) (dx = (a).x - (b).x, dy = (a).y - (b).y, dz = (a).z - (b).z, SquareRoot0(dx * dx + dy * dy + dz * dz))

void InitPlatforms(void) {
    short i;
    Plat *p;
    PlatState *s;
    int d;
    int dx, dy, dz;
    unsigned short v;

    D_800B0C58 = 0;
    if (gLevelSections[16] != 0 && (v = gLevelSections[16]->count, v % 5 == 0) && v >= 5) {
        D_800B0C58 = v / 5;
        if (D_800B0C58 > 32) {
            D_800B0C58 = 32;
        }
        p = gLevelSections[16]->plats;
        s = D_800D19C0;
        for (i = 0; i < D_800B0C58; i++, p++, s++) {
            s->d0 = DIST(p->p[1], p->p[0]);
            s->d1 = DIST(p->p[2], p->p[0]);
            d = DIST(p->p[3], p->p[2]);
            if (d < 25) {
                s->wait = 0;
                s->move = 0;
            } else {
                s->wait = d * 60 / 50;
                d = DIST(p->p[4], p->p[3]);
                if (d < 25) {
                    s->wait = 0;
                    s->move = 0;
                } else {
                    s->move = d * 60 / 50;
                }
            }
            s->on = 1;
        }
    }
}
