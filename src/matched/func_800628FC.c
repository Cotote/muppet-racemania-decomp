#include "common.h"
/* Notes: n is reused as pad index, clamped time, path fraction and step count. q is built as a byte offset + e. */
/* UpdateLaunchPad - "launch pad" sequence: if the racer touches one of the pads in track section 22 (5 points
 * each), it is pulled onto the pad (0..60), carried along the pad's path (60..120), then rises to the exit
 * point with growing scale (120..180); the timer f4B6 advances by the frame step. */
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; u16 pad; P3 pts[1]; } CPList;
typedef struct {
    int x, y, z;
    short f0C, dir, f10;    /* 0x00C */
    u8 pad12[0x2D6 - 0x12];
    short f2D6, f2D8, f2DA; /* 0x2D6 */
    u8 pad2DC[0x2F4 - 0x2DC];
    int vx, vy, vz;         /* 0x2F4 */
    u8 pad300[0x442 - 0x300];
    short scale;            /* 0x442 */
    u8 pad444[0x4B6 - 0x444];
    u8 t;                   /* 0x4B6 */
    u8 pad4B7[0x4DD - 0x4B7];
    u8 f4DD;                /* 0x4DD */
    u8 pad4DE[0x4E7 - 0x4DE];
    s8 pad;                 /* 0x4E7 */
    u8 pad4E8[0x4F1 - 0x4E8];
    s8 f4F1;                /* 0x4F1 */
} Racer;
extern CPList *gLevelSections[];
extern int gGroundY;
extern int gTicks;
extern int ratan2(int, int);
extern void QueryGround(int, int, int);
int abs(int);


void UpdateLaunchPad(Racer *r) {
    P3 *e;
    int dx, dy, dz;
    int tz;
    int x10;
    int d15;
    short n;
    int z10;
    int ty;
    int tx;
    int y10;
    P3 *q;
    short t;

    if (r->f4F1 != -1 || gLevelSections[22] == 0)
        return;
    if ((gLevelSections[22]->n % 5) != 0 || gLevelSections[22]->n < 5)
        return;
    tx = r->x >> 5;
    ty = r->y >> 5;
    tz = r->z >> 5;
    if (r->pad == -1) {
        e = gLevelSections[22]->pts;
        x10 = r->x >> 10;
        y10 = r->y >> 10;
        z10 = r->z >> 10;
        for (n = 0; n < (gLevelSections[22]->n / 5); n++, e += 5) {
            dx = (e->x >> 5) - x10;
            dy = (e->y >> 5) - y10;
            dz = (e->z >> 5) - z10;
            if (dx * dx + dy * dy + dz * dz < 0x90) {
                r->pad = n;
                r->t = 0;
                r->f4DD |= 8;
                goto found;
            }
        }
        if (r->pad == -1)
            return;
    }
found:
    t = r->t;
    e = &gLevelSections[22]->pts[r->pad * 5];
    if ((u8)t < 60) {
        n = abs((u8)t - 60);
        tx = e->x << 5;
        ty = e->y << 5;
        tz = e->z << 5;
        if (n < 0)
            n = 0;
        else if (n > 60)
            n = 60;
        r->scale = (n << 12) / 60;
    } else if (t >= 60 && t < 120) {
        n = 60;
        q = (P3 *)(((t - 60) * 4 / n) * sizeof(P3) + (int)e);
        d15 = 15;
        n = ((t - 60) % d15) << 5;
        tx = (q->x << 5) + (q[1].x - q->x) * n / d15;
        ty = (q->y << 5) + (q[1].y - q->y) * n / d15;
        tz = (q->z << 5) + (q[1].z - q->z) * n / d15;
        r->scale = 0;
        r->dir = ratan2(e[4].x - e[0].x, e[4].z - e[0].z) & 0xFFF;
        r->f2D6 = 0;
        r->f2D8 = -0x1000;
        r->f2DA = 0;
        r->f0C = 0;
        r->f10 = 0;
    } else if ((unsigned)(t - 120) < 60) {
        QueryGround(e[4].x << 5, e[4].y << 5, e[4].z << 5);
        ty = gGroundY;
        tx = e[4].x << 5;
        tz = e[4].z << 5;
        n = r->t + (u16)-120;
        if (n < 0)
            n = 0;
        else if (n > 60)
            n = 60;
        r->scale = (n << 12) / 60;
    } else {
        r->pad = -1;
        r->scale = 0x1000;
    }
    if (r->t < 180) {
        n = gTicks;
        do {
            r->x += (tx - r->x) / 16;
            r->y += (ty - r->y) / 16;
            r->z += (tz - r->z) / 16;
        } while (--n > 0);
        r->vx = 0;
        r->vy = 0;
        r->vz = 0;
        r->t += gTicks;
        if (r->t > 180)
            r->t = 180;
    }
}
