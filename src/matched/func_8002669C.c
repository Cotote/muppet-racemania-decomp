#include "common.h"
/* UpdateRacerVisibility - for every racer: distance band from camera `c` (0-32) and, if near enough and on screen
 * (IsRacerOnScreen), the "visible" flags. UpdateOneRacerVisibility after it is the same check for one racer. */
typedef struct {
    int x, y, z;
    u8 pad00C[6];
    u16 flags;              /* 0x012 */
    u8 pad014[0x4B4 - 0x14];
    u8 dist;                /* 0x4B4 */
    u8 pad4B5[0x504 - 0x4B5];
} Racer;
typedef struct { u8 pad[0x28]; int x, y, z; } Cam;
extern Racer gRacers[];
extern short gNumRacers, gNumExtraRacers;
extern int gCourse;
extern short IsRacerOnScreen(Racer *);

static inline void Vis(Racer *r, Cam *c) {
    int dx, dy, dz, d;
    int ok;
    r->flags = 0;
    dx = (r->x - c->x) >> 10;
    dy = (r->y - c->y) >> 10;
    dz = (r->z - c->z) >> 10;
    d = dx * dx + dy * dy + dz * dz;
    if (d > 0x24000)
        r->dist = 0x20;
    else
        r->dist = d / 4608;
    if (gCourse == 0x1E)
        ok = r->dist < 0x20;
    else
        ok = r->dist < 0x10;
    if (ok && IsRacerOnScreen(r))
        r->flags |= 0x4001;
}

void UpdateRacerVisibility(Cam *c) {
    Racer *r;
    short i;
    r = gRacers;
    for (i = 0; i < gNumRacers + gNumExtraRacers; i++, r++)
        Vis(r, c);
}

void UpdateOneRacerVisibility(Racer *r, Cam *c) {
    int dx, dy, dz, d;
    int ok;
    r->flags = 0;
    dx = (r->x - c->x) >> 10;
    dy = (r->y - c->y) >> 10;
    dz = (r->z - c->z) >> 10;
    d = dx * dx + dy * dy + dz * dz;
    if (d > 0x24000)
        r->dist = 0x20;
    else
        r->dist = d / 4608;
    if (gCourse == 0x1E)
        ok = r->dist < 0x20;
    else
        ok = r->dist < 0x10;
    if (ok && IsRacerOnScreen(r))
        r->flags |= 0x4001;
}
