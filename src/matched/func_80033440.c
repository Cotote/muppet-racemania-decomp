#include "common.h"
/* UpdateSkidMarks - skid marks: for each wheel of racer `p`, fades its skid intensity in (drifting,
 * sliding on a surface, braking) or out, and when the wheel has moved at least its mark length this
 * frame, adds a 4-corner skid decal (gFlashes ring of 32) rotated into the racer's matrix.
 * Notes: r and sv are copies of hw and sn; both are used again at the end (as 0), which is what makes
 * GCC keep the copies. The order of the decal stores also matters. */
typedef struct {
    int x, ox, y, oy, z, oz;
    u16 f18;
    char pad1A[2];
    u16 f1C;
    char pad1E[6];
    short f24;
    u16 f26;
    char pad28[3];
    u8 f2B;
} Wheel;
typedef struct {
    int x, y, z;
    char padC[2];
    u16 fE;
    char pad10[4];
    Wheel w[1];
} PHead;
typedef struct {
    char pad0[0x170];
    u8 f170, f171;
    char pad172[0x18C - 0x172];
    short m[3][3];
    char pad19E[0x486 - 0x19E];
    short f486;
    char pad488[0x4B9 - 0x488];
    u8 f4B9;
    char pad4BA[0x4C4 - 0x4BA];
    u8 f4C4;
    char pad4C5[0x4C9 - 0x4C5];
    u8 f4C9;
    char pad4CA[0x4E0 - 0x4CA];
    s8 f4E0, f4E1;
} Player;
typedef struct {
    int x, y, z;
    short v[4][3];
    u8 f24, f25, f26, f27;
    short f28, f2A;
    u8 f2C, f2D, f2E, f2F, f30, f31, f32, f33;
} Skid;
extern int gTicks;
extern u8 D_800B07EC;
extern Skid gFlashes[];
extern short gSinTable[];
extern short *gCosTable;
int SquareRoot0(int);
int ratan2(int, int);

void UpdateSkidMarks(Player *p) {
    short i;
    Wheel *w;
    short dx, dz;
    short len;
    short a;
    int sn, hw, sv;
    short cs;
    short cx[4], cz[4], cy[4];
    Skid *d;
    short l, f;
    int r;

    w = ((PHead *)p)->w;
    for (i = 0; i < p->f171; i++, w++) {
        if (p->f4E0 != 0 &&
            (p->f4C9 != 0 || ((w->f26 & 1) && (p->f486 != 0 || p->f4C4 != 0 || p->f4B9 != 0)) || p->f4E1 != 0)) {
            w->f2B += gTicks * 5;
            if ((s8)w->f2B > 0x55)
                w->f2B = 0x55;
        } else {
            w->f2B -= gTicks * 4;
            if ((s8)w->f2B < 0)
                w->f2B = 0;
        }
        if (p->f4E0 == 0 || (s8)w->f2B == 0)
            continue;
        dx = (w->x - w->ox) >> 5;
        dz = (w->z - w->oz) >> 5;
        len = SquareRoot0(dx * dx + dz * dz) * 8 / gTicks;
        if (len < w->f24)
            continue;
        a = ratan2(dx, dz) - ((PHead *)p)->fE;
        if (a > 0x800)
            a -= 0x1000;
        else if (a < -0x800)
            a += 0x1000;
        f = -len;
        hw = w->f24 / 2;
        l = -hw;
        sn = gSinTable[a & 0xFFF] / 4;
        cs = gCosTable[a & 0xFFF] / 4;
        sv = sn;
        cx[0] = -(w->f18 + l * cs / 4096);
        cz[0] = -(w->f1C + -(l * sv) / 4096);
        r = hw;
        cx[1] = -(w->f18 + r * cs / 4096);
        cz[1] = -(w->f1C + -(r * sv) / 4096);
        cx[2] = -(w->f18 + (r * cs + f * sv) / 4096);
        cz[2] = -(w->f1C + (-(r * sv) + f * cs) / 4096);
        cx[3] = -(w->f18 + (l * cs + f * sv) / 4096);
        cz[3] = -(w->f1C + (-(l * sv) + f * cs) / 4096);
        d = &gFlashes[D_800B07EC];
        d->x = ((PHead *)p)->x;
        d->y = ((PHead *)p)->y;
        d->z = ((PHead *)p)->z;
        d->v[0][0] = (cx[0] * p->m[0][0] + cz[0] * p->m[0][2]) >> 12;
        d->v[0][1] = (cx[0] * p->m[1][0] + cz[0] * p->m[1][2]) >> 12;
        d->v[0][2] = (cx[0] * p->m[2][0] + cz[0] * p->m[2][2]) >> 12;
        d->v[1][0] = (cx[1] * p->m[0][0] + cz[1] * p->m[0][2]) >> 12;
        d->v[1][1] = (cx[1] * p->m[1][0] + cz[1] * p->m[1][2]) >> 12;
        d->v[1][2] = (cx[1] * p->m[2][0] + cz[1] * p->m[2][2]) >> 12;
        d->v[2][0] = (cx[2] * p->m[0][0] + cz[2] * p->m[0][2]) >> 12;
        d->v[2][1] = (cx[2] * p->m[1][0] + cz[2] * p->m[1][2]) >> 12;
        d->v[2][2] = (cx[2] * p->m[2][0] + cz[2] * p->m[2][2]) >> 12;
        d->v[3][0] = (cx[3] * p->m[0][0] + cz[3] * p->m[0][2]) >> 12;
        d->v[3][1] = (cx[3] * p->m[1][0] + cz[3] * p->m[1][2]) >> 12;
        d->v[3][2] = (cx[3] * p->m[2][0] + cz[3] * p->m[2][2]) >> 12;
        sv = 0;
        d->f2E = 0x80;
        d->f2F = 1;
        r = 0;
        d->f30 = r;
        l = (s8)w->f2B * 3;
        d->f24 = 0xF;
        d->f26 = 2;
        d->f33 = l;
        d->f27 = 2;
        d->f28 = 0x40;
        d->f2A = 1;
        d->f25 = 0xF;
        d->f32 = l;
        d->f2C = 0x14;
        d->f2D = sv;
        d->f31 = l;
        if (++D_800B07EC == 0x20)
            D_800B07EC = 0;
    }
}
