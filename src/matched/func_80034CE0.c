#include "common.h"
/* InitGateGrid - sets up the camera-gate grid: either a fixed 10x10 grid (mode 0x1E) or 11x3 cells per
 * gate pair from level section 11 (angle via atan2, cell size from the gate width, track section of the
 * midpoint), then fills the cell table D_800D6CB0 with x/y offsets. `z` is a zero variable (gives a
 * register store, cse does not cross the loop label). */
typedef struct { int x, y, z; } P3;
typedef struct { P3 a, b; } Seg;
typedef struct { u16 n; short pad; Seg e[1]; } SegTbl;
typedef struct { short x, y, z, pad[5]; } Cell;
extern int gCourse;
extern SegTbl *gLevelSections[];
extern short D_800B0AA0[];
extern short D_800B0E5A[];
extern int D_800B0C90[];
extern Cell D_800D6CB0[];
short D_800B0EC8;
short D_800B0ECA;
s8 D_800B0E94;
short D_800B0E58[2];
s8 D_800AFEE0;
extern int ratan2(int, int);
extern int SquareRoot0(int);
extern int GetTrackProgress(int, int);

void InitGateGrid(void) {
    Seg *s;
    short i;
    short k, x, y, w, h, z;
    Cell *c;
    short dx, dz;
    int len;
    if (gCourse == 0x1E) {
        D_800B0EC8 = 10;
        D_800B0ECA = 10;
        D_800B0E94 = 1;
        D_800B0E58[0] = 0xF0;
        D_800B0E5A[0] = 0xC0;
        D_800AFEE0 = 2;
    } else {
        if (gLevelSections[11] != 0 && !(gLevelSections[11]->n & 1) && (gLevelSections[11]->n >> 1) < 3) {
            s = gLevelSections[11]->e;
            D_800B0EC8 = 11;
            D_800B0ECA = 3;
            D_800B0E94 = gLevelSections[11]->n >> 1;
            for (i = 0; i < D_800B0E94; i++, s++) {
                dx = s->b.x - s->a.x;
                dz = s->b.z - s->a.z;
                D_800B0AA0[i] = (ratan2(dx, dz) + 0x400) & 0xFFF;
                len = SquareRoot0(dx * dx + dz * dz) / (D_800B0EC8 - 1);
                D_800B0E58[i * 2] = len;
                D_800B0E5A[i * 2] = len;
                D_800B0C90[i] = GetTrackProgress((s->a.x + s->b.x) / 2, (s->a.z + s->b.z) / 2);
            }
            D_800AFEE0 = 1;
        } else {
            D_800B0E94 = 0;
            D_800AFEE0 = 0;
            return;
        }
    }
    c = D_800D6CB0;
    z = 0;
    w = D_800B0E58[0];
    h = D_800B0E5A[0];
    y = (h - D_800B0ECA * h) / 2;
    for (i = 0; i < D_800B0ECA; i++) {
        x = (w - D_800B0EC8 * w) / 2;
        for (k = 0; k < D_800B0EC8; k++) {
            c->x = x;
            c->y = y;
            c->z = z;
            c++;
            x += w;
        }
        y += h;
    }
}
