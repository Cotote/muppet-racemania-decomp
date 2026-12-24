#include "names.h"
/* UpdateWobble - per-frame wobble animation: advances several angle accumulators by gTicks,
 * eases two pairs of random target angles (new targets from the random byte stream gRandomBytes),
 * derives two direction vectors from them, steps six more angles and four phase-shifted angles
 * around the camera yaw. The outputs at 0x800B0DC0/0CB0/0CA0/0EA8 are SVECTORs (their stores keep
 * the target order only as struct fields). */
typedef struct { short vx, vy, vz, pad; } SV;
extern int gTicks;
extern short gSinTable[];
extern short *gCosTable;
extern signed char *gRandomBytes;
extern int gFrameCount;
typedef struct { char pad[0x54]; unsigned short f54; } Cam;
extern Cam *gCamera;
unsigned short D_800AFEF0, D_800AFEF2;
unsigned short D_800AFEF6;
unsigned short D_800AFEF8, D_800AFEFA;
short D_800AFEFC, D_800AFEFE, D_800AFF00, D_800AFF02;
short D_800AFF04, D_800AFF06, D_800AFF08, D_800AFF0A;
extern short D_800A889C[];
extern short D_800A88A8[];
SV D_800B0DC0;
SV D_800B0CB0;
SV D_800B0CA0;
SV D_800B0EA8;
typedef struct { short x, y, z, w; } SV4;
SV4 D_800B0B90;

#define APPROACH(c, t, s)        \
    if ((c) > (t)) {             \
        (c) -= (s);              \
        if ((c) < (t))           \
            (c) = (t);           \
    } else if ((c) < (t)) {      \
        (c) += (s);              \
        if ((t) < (c))           \
            (c) = (t);           \
    }

void UpdateWobble(void) {
    short i, b, c;

    D_800AFEF0 = (D_800AFEF0 + (gTicks << 5)) & 0xFFF;
    D_800AFEF2 = (D_800AFEF2 + (gTicks << 6)) & 0xFFF;
    D_800B0DC0.vx = (gSinTable[D_800AFEF0] / 64) & 0xFFF;
    D_800B0DC0.vy = D_800AFEF2;
    D_800B0DC0.vz = 0;
    D_800AFEF6 = (D_800AFEF6 + gTicks * 38) & 0xFFF;
    D_800AFEF8 = (D_800AFEF8 + gTicks * 67) & 0xFFF;
    D_800AFEFA = (D_800AFEFA + gTicks * 34) & 0xFFF;
    D_800B0CB0.vx = (gSinTable[D_800AFEF6] / 64) & 0xFFF;
    D_800B0CB0.vy = D_800AFEF8;
    D_800B0CB0.vz = (gSinTable[D_800AFEFA] / 64) & 0xFFF;

    APPROACH(D_800AFF04, D_800AFF06, gTicks * 16);
    APPROACH(D_800AFF08, D_800AFF0A, gTicks * 16);
    if (D_800AFF04 == D_800AFF06)
        D_800AFF06 = *gRandomBytes++ * 4;
    if (D_800AFF08 == D_800AFF0A)
        D_800AFF0A = *gRandomBytes++ * 4;
    i = (gSinTable[D_800AFF04 & 0xFFF] / 64) & 0xFFF;
    b = (gSinTable[D_800AFF08 & 0xFFF] / 32) & 0xFFF;
    D_800B0CA0.vx = -gSinTable[b] >> 2;
    c = gCosTable[b];
    D_800B0CA0.vy = -(c * gCosTable[i]) >> 16;
    D_800B0CA0.vz = (c * gSinTable[i]) >> 16;

    APPROACH(D_800AFEFC, D_800AFEFE, gTicks << 5);
    APPROACH(D_800AFF00, D_800AFF02, gTicks << 5);
    if (D_800AFEFC == D_800AFEFE)
        D_800AFEFE = *gRandomBytes++ * 4;
    if (D_800AFF00 == D_800AFF02)
        D_800AFF02 = *gRandomBytes++ * 4;
    i = (gSinTable[D_800AFEFC & 0xFFF] / 32) & 0xFFF;
    b = (gSinTable[D_800AFF00 & 0xFFF] / 32) & 0xFFF;
    D_800B0EA8.vx = -gSinTable[b] >> 2;
    c = gCosTable[b];
    D_800B0EA8.vy = -(c * gCosTable[i]) >> 16;
    D_800B0EA8.vz = (c * gSinTable[i]) >> 16;

    for (i = 0; i < 6; i++)
        D_800A889C[i] = (D_800A889C[i] + D_800A88A8[i] * gTicks) & 0xFFF;

    i = (gFrameCount & 0x3F) << 6;
    D_800B0B90.x = (gCamera->f54 + gSinTable[i] / 64) & 0xFFF;
    i = (i + 0x400) & 0xFFF;
    D_800B0B90.y = (gCamera->f54 + gSinTable[i] / 64) & 0xFFF;
    i = (i + 0x400) & 0xFFF;
    D_800B0B90.z = (gCamera->f54 + gSinTable[i] / 64) & 0xFFF;
    i = (i + 0x400) & 0xFFF;
    D_800B0B90.w = (gCamera->f54 + gSinTable[i] / 64) & 0xFFF;
}
