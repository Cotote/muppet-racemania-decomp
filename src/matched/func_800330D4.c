#include "common.h"
/* SpawnFlash - spawns a spark/flash effect in the 32-slot effect ring at (x, y, z): builds its
 * quad corners from the orientation of `src` (or the identity when none) scaled by `size`. */
typedef struct { short m[3][3]; } Mat3;
typedef struct { short pad[4]; short rx, ry, rz; } Src;
typedef struct {
    int x, y, z;                /* 0x00 */
    short a[3];                 /* 0x0C */
    short b[3];                 /* 0x12 */
    short c[3];                 /* 0x18 */
    short d[3];                 /* 0x1E */
    u8 f24, f25, f26, f27;
    short f28, f2A;
    u8 f2C, f2D, f2E, f2F, f30, f31, f32, f33;
} Fx;
extern Mat3 D_800A87B0;
extern short gAimYaw, gAimPitch;
extern u8 D_800B07EC;
extern Fx gFlashes[];
extern int AimAt(short, short, short);
extern int MakeMatrixZY(short, short, Mat3 *);

void SpawnFlash(int x, int y, int z, Src *src, short size) {
    Mat3 m;
    Fx *f;

    if (src != 0) {
        AimAt(src->rx, src->ry, src->rz);
        MakeMatrixZY(gAimPitch, gAimYaw, &m);
    } else {
        m = D_800A87B0;
        gAimYaw = 0;
        gAimPitch = 0;
    }
    f = &gFlashes[D_800B07EC];
    f->x = x;
    f->y = y;
    f->z = z;
    f->a[0] = (-size * m.m[0][0] + size * m.m[0][2]) >> 12;
    f->a[1] = (-size * m.m[1][0] + size * m.m[1][2]) >> 12;
    f->a[2] = (-size * m.m[2][0] + size * m.m[2][2]) >> 12;
    f->b[0] = (size * m.m[0][0] + size * m.m[0][2]) >> 12;
    f->b[1] = (size * m.m[1][0] + size * m.m[1][2]) >> 12;
    f->b[2] = (size * m.m[2][0] + size * m.m[2][2]) >> 12;
    f->c[0] = (size * m.m[0][0] + -size * m.m[0][2]) >> 12;
    f->c[1] = (size * m.m[1][0] + -size * m.m[1][2]) >> 12;
    f->c[2] = (size * m.m[2][0] + -size * m.m[2][2]) >> 12;
    f->d[0] = (-size * m.m[0][0] + -size * m.m[0][2]) >> 12;
    f->d[1] = (-size * m.m[1][0] + -size * m.m[1][2]) >> 12;
    f->d[2] = (-size * m.m[2][0] + -size * m.m[2][2]) >> 12;
    f->f24 = 0x60;
    f->f25 = 0xE0;
    f->f2C = 0x15;
    f->f2D = 0xD;
    f->f2E = 0x40;
    f->f26 = 0x20;
    f->f28 = 0x20;
    f->f2F = 0x82;
    f->f27 = 0x20;
    f->f30 = 2;
    f->f2A = 0x20;
    f->f31 = 0x80;
    f->f32 = 0x80;
    f->f33 = 0x80;
    if (++D_800B07EC == 32)
        D_800B07EC = 0;
}
