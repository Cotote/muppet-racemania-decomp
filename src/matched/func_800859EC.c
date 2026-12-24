#include "common.h"
/* UpdateLevelObjects - per-frame level animation: track-specific spinning parts, the 8 spinners of
 * D_800BC648, the D_800B0F2E animated objects (rotation speed fades in/out with their trigger,
 * applied gTicks times), their lifts (wait timer, travel between min and max, wheel angle, moving
 * the attached objects by the travel), a pulsing part on track 9, wheel spin on track 23, and the
 * 3 * D_800B0E00 pad models. j is reused for the lift angle, the pulse and the attached-part loop. */
typedef struct { short a, b; } Spin;
typedef struct {
    u16 rx, ry, rz;     /* 0x00 */
    short sx, vx;       /* 0x06 */
    short sy, vy;       /* 0x0A */
    short sz, vz;       /* 0x0E */
    short obj;          /* 0x12 */
    short obj2;         /* 0x14 */
    s8 fade;            /* 0x16 */
    u8 lift;            /* 0x17 */
    u8 n;               /* 0x18 */
    u8 n2;              /* 0x19 */
    s8 trig;            /* 0x1A */
    u8 pad1B;
} Obj;                  /* 0x1C */
typedef struct {
    int pos, min, max;  /* 0x00 */
    u16 tmin, tmax;     /* 0x0C */
    short timer;        /* 0x10 */
    s8 dir;             /* 0x12 */
    u8 ang;             /* 0x13 */
} Lift;                 /* 0x14 */
typedef struct { s8 on; u8 pad[11]; } Trig;
typedef struct {
    int x, y, z;
    u8 pad0C[0x1C];
    short f28, f2A;
} Pad;
extern int gCourse;
extern int gTicks;
extern int gFrameCount;
extern s8 D_800B0E00;
extern s8 D_800B0E01;
extern short D_800B0F2E;
extern short D_800A889C[];
extern short D_800A889E, D_800A88A0;
extern Spin D_800BC648[];
extern Obj D_800D8630[];
extern Trig D_800D19C8[];
extern Lift D_800DD708[];
extern Pad D_800D15A0[];
extern void RotateObject(int, short, short, short);
extern void ScaleObject(int, short, int, int);
extern void MoveObjectTo(int, int, int, int);
extern void MoveObjectBy(int, int, int, int);
extern void RaiseTrackPart(int, int);

void UpdateLevelObjects(void) {
    short i, j, n, k;
    Obj *o;
    Lift *e;
    int old, d;
    short idx;

    switch (gCourse) {
    case 15:
        RotateObject(5, D_800A889C[0], D_800A889E, D_800A88A0);
        RotateObject(6, 0, D_800A889E, 0);
        break;
    case 14:
        RotateObject(1, D_800A889C[0], D_800A889E, D_800A88A0);
        break;
    case 25:
        RotateObject(0x1C, D_800A889C[0], D_800A889E, D_800A88A0);
        RotateObject(0x1D, D_800A889C[0], D_800A889E, D_800A88A0);
        RotateObject(0x1E, D_800A889C[0], D_800A889E, D_800A88A0);
        break;
    }
    for (i = 0; i < 8; i++)
        D_800BC648[i].a = (D_800BC648[i].a + D_800BC648[i].b * gTicks) & 0xFFF;
    o = D_800D8630;
    for (i = 0; i < D_800B0F2E; i++, o++) {
        n = gTicks;
        do {
            if (o->trig != -1 && D_800D19C8[o->trig].on == 0) {
                o->fade -= 2;
                if (o->fade < 0)
                    o->fade = 0;
            } else {
                o->fade += 2;
                if (o->fade > 0x40)
                    o->fade = 0x40;
            }
            o->vx = o->sx * o->fade / 64;
            o->vy = o->sy * o->fade / 64;
            o->vz = o->sz * o->fade / 64;
            o->rx += o->vx;
            o->ry += o->vy;
            o->rz += o->vz;
        } while (--n > 0);
        o->rx &= 0xFFF;
        o->ry &= 0xFFF;
        o->rz &= 0xFFF;
        k = o->obj;
        if (k != -1) {
            for (idx = 0; idx < o->n; idx++)
                RotateObject(k + idx, o->rx, o->ry, o->rz);
        }
    }
    o = D_800D8630;
    for (i = 0; i < D_800B0F2E; i++, o++) {
        idx = (s8)o->lift;
        if (idx == -1 || idx >= D_800B0E01)
            continue;
        e = &D_800DD708[idx];
        old = e->pos;
        if (e->timer != -1) {
            e->timer -= gTicks;
            if (e->timer <= 0) {
                e->timer = -1;
                if (e->pos == e->min)
                    e->dir = 0x39;
                else
                    e->dir = -0x39;
            }
        }
        if (e->timer == -1) {
            e->pos += e->dir;
            if (e->pos >= e->max) {
                e->pos = e->max;
                e->dir = 0;
                e->timer = e->tmax;
            } else if (e->pos <= e->min) {
                e->pos = e->min;
                e->dir = 0;
                e->timer = e->tmin;
            }
        }
        j = e->ang;
        if (e->dir > 0)
            j += gTicks;
        else if (e->dir < 0)
            j -= gTicks;
        d = e->pos - old;
        e->ang = j;
        if (d != 0 && o->obj2 != -1) {
            for (j = 0; j < o->n2; j++)
                RaiseTrackPart(o->obj2 + j, d);
        }
        if (gCourse == 9 && idx == 0) {
            j = gFrameCount % 48;
            j = j < 0x10 ? j * 256 : (0x30 - j) * 128;
            ScaleObject(0x50, j, 0x1000, 0x1000);
            ScaleObject(0x51, j, 0x1000, 0x1000);
            ScaleObject(0x52, j, 0x1000, 0x1000);
            ScaleObject(0x53, j, 0x1000, 0x1000);
        }
        if (o->obj != -1) {
            for (j = 0; j < o->n; j++) {
                if (d != 0)
                    MoveObjectBy(o->obj + j, 0, d, 0);
                if (gCourse == 0x17 && i >= 3 && i < 9 && j >= 2 && j < 4)
                    RotateObject(o->obj + j, 0, 0, (D_800DD708[idx].ang & 0x7F) << 5);
            }
        }
    }
    if (D_800B0E00 != 0) {
        for (i = 0; i < D_800B0E00 * 3; i++) {
            MoveObjectTo(i + 0x30, D_800D15A0[i].x >> 5, (D_800D15A0[i].y >> 5) - 0x400, D_800D15A0[i].z >> 5);
            RotateObject(i + 0x30, D_800D15A0[i].f28, 0, D_800D15A0[i].f2A);
        }
    }
}
