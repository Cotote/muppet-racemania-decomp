#include "common.h"
/* SnapRacerToPad - snaps racer `p` onto a free pad (24 pads, within 16 units, only when not already on
 * one and allowed), or releases the pad when it gets deactivated; while on a pad the racer slides 1/16
 * of the way to its centre each frame and its velocity is recomputed from the move. */
typedef struct {
    int x, y, z;
    u8 pad0C[0x1A];
    u8 active;          /* 0x26 */
    s8 owner;           /* 0x27 */
    u8 pad28[4];
} Pad;                  /* 0x2C */
typedef struct {
    int x, y, z;        /* 0x000 */
    u8 pad0C[0x2DC];
    int ox, oy, oz;     /* 0x2E8 */
    int vx, vy, vz;     /* 0x2F4 */
    u8 pad300[0x1D7];
    u8 id;              /* 0x4D7 */
    u8 pad4D8[5];
    u8 flags;           /* 0x4DD */
    u8 pad4DE[2];
    s8 f4E0;
    u8 pad4E1[7];
    s8 pad_idx;         /* 0x4E8 */
    s8 f4E9;
    u8 pad4EA[7];
    s8 f4F1;
} Racer;
s8 D_800B0E00;
extern int gTicks;
extern Pad D_800D15A0[];

void SnapRacerToPad(Racer *p) {
    short i;
    int x, y, z;
    int sx, sy, sz;
    int dx, dy, dz;

    if (p->f4F1 == -1 && D_800B0E00 != 0 && p->f4E9 == 0) {
        x = p->x;
        y = p->y;
        z = p->z;
        if (p->pad_idx == -1) {
            if (p->f4E0 == 0) {
                sx = x >> 10;
                sy = y >> 10;
                sz = z;
                sz >>= 10;
                for (i = 0; i < 24; i++) {
                    if (D_800D15A0[i].owner == -1) {
                        dx = (D_800D15A0[i].x >> 10) - sx;
                        dy = (D_800D15A0[i].y >> 10) - sy;
                        dz = (D_800D15A0[i].z >> 10) - sz;
                        if (dx * dx + dy * dy + dz * dz < 256) {
                            p->pad_idx = i;
                            D_800D15A0[i].owner = p->id;
                            p->flags |= 8;
                            goto move;
                        }
                    }
                }
            }
        } else if (D_800D15A0[p->pad_idx].active) {
            D_800D15A0[p->pad_idx].owner = -1;
            p->pad_idx = -1;
        }
        if (p->pad_idx != -1) {
        move:
            p->x += (D_800D15A0[p->pad_idx].x - p->x) / 16;
            p->y += (D_800D15A0[p->pad_idx].y - p->y) / 16;
            p->z += (D_800D15A0[p->pad_idx].z - p->z) / 16;
            p->vx = (p->x - p->ox) / gTicks;
            p->vy = (p->y - p->oy) / gTicks;
            p->vz = (p->z - p->oz) / gTicks;
        }
    }
}
