#include "common.h"
/* AnimateGateGrid - animates the camera-gate grid (see InitGateGrid): two phase angles advance each
 * frame and every cell gets a wave offset (product of two sines) and a brightness from it. */
typedef struct { short a, b; } Ang;
typedef struct { short x, y, z, pad, ox, oy, oz, col; } Cell;
extern Cell D_800D6CB0[];
extern short gSinTable[];
s8 D_800AFEE0;
short D_800AFEE4[2] = { 0, 0 };
short D_800B0EC8;
short D_800B0ECA;

int abs(int);

void AnimateGateGrid(void) {
    Ang ang;
    Cell *c;
    short i, j;
    short w;
    int v, z, d, e;
    if (D_800AFEE0 == 0)
        return;
    D_800AFEE4[0] = (D_800AFEE4[0] + (D_800AFEE0 == 1 ? 0x37 : 0x23)) & 0xFFF;
    D_800AFEE4[1] = (D_800AFEE4[1] + (D_800AFEE0 == 1 ? 0x3E : 0x2A)) & 0xFFF;
    c = D_800D6CB0;
    ang.a = D_800AFEE4[0];
    for (j = 0; j < D_800B0ECA; j++) {
        ang.b = D_800AFEE4[1];
        for (i = 0; i < D_800B0EC8; i++) {
            c->ox = c->x;
            c->oy = c->y;
            w = gSinTable[ang.a] * gSinTable[ang.b] / 16384;
            d = w;
            z = c->z;
            if (D_800AFEE0 == 1)
                e = z + d / 64;
            else
                e = z + d / 256;
            c->oz = e;
            if (D_800AFEE0 == 2)
                c->oz = e + 1000;
            v = abs(w / 128);
            c->col = 0xA0 - v;
            c++;
            ang.b = (ang.b + 500) & 0xFFF;
        }
        ang.a = (ang.a + 0x179) & 0xFFF;
    }
}
