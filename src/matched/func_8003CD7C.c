#include "common.h"
/* UpdateRacerTilt - turns the "up" vector (0, 4096, 0) by the racer's roll, pitch and (negative) yaw
 * and stores two tilt angles of the result (f470, and f474 scaled by f390). */
typedef struct {
    u8 pad0[0xC];
    short rx, ry, rz;
    u8 pad12[0x37E];
    int f390;
    u8 pad394[0xC];
    int f3A0;
    u8 pad3A4[0x14];
    int f3B8;
    u8 pad3BC[0xB4];
    short f470;
    short pad472;
    short f474;
    u8 pad476[0x60];
    s8 f4D6;
} Racer;
int ratan2(int, int);
extern short gSinTable[];
extern short *gCosTable;

void UpdateRacerTilt(Racer *p) {
    int x, y, z;
    int sz, cz, sx, cx, sy, cy;
    int t, t2;
    int a;
    int k;

    x = 0;
    y = 0x1000;
    z = 0;
    sx = gSinTable[p->rx] >> 2;
    cx = gCosTable[p->rx] >> 2;
    a = -p->ry & 0xFFF;
    sy = gSinTable[a] >> 2;
    cy = gCosTable[a] >> 2;
    sz = gSinTable[p->rz] >> 2;
    cz = gCosTable[p->rz] >> 2;
    t = x;
    x = (t * cz - y * sz) / 4096;
    y = (t * sz + y * cz) / 4096;
    t = x;
    t2 = (y * cx - z * sx) / 4096;
    z = (y * sx + z * cx) / 4096;
    x = (t * cy + z * sy) / 4096;
    y = t2;
    z = (-(t * sy) + z * cy) / 4096;
    k = p->f390;
    p->f474 = (-ratan2(x, y) * k) >> 18;
    p->f470 = ratan2(x, y);
    if (p->f4D6 != 0) {
        p->f3A0 = 0;
        p->f3B8 = 0;
    }
}
