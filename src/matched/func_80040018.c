#include "names.h"
/* CollideRacers (+ its tail func_80040428) - car-vs-car collision. MATCHED.
 *
 * func_80040428 has no prologue: it is the tail (+0x410..0x18C0) of CollideRacers, one 0x18C0-byte
 * function that splat split in two. This file contains the WHOLE function and defines func_80040428
 * as an alias at +0x410 (top-level asm at the end of the file).
 *
 * What it does: car-vs-car collision for two cars a/b - proximity bookkeeping, vertical/radius overlap
 * test, then either "bump" handling (sounds, score, speed swap) or an elastic push apart in the cars'
 * contact frame (rotate velocities, swap the normal components, rotate back), spin/wobble kicks,
 * sparks at the contact point (SpawnStreak) and the hit flags.
 *
 * GCC 2.7.2 -O2 -G8, maspsx 2.56, as -G0:
 *   verify.py ... CollideRacers --size 0x18C0 : EXACT CollideRacers: all 6336 bytes identical at 0x80040018
 *   verify.py ... CollideRacers --size 0x410  : EXACT CollideRacers: all 1040 bytes identical at 0x80040018
 *   verify.py ... func_80040428               : EXACT func_80040428: all 5296 bytes identical at 0x80040428
 *
 * Matching notes:
 *  - rel[] is written through a walking pointer (*rp++ = ..; *rp = ..): such stores are not
 *    "in struct" for GCC 2.7 alias analysis, so the following loads may be scheduled above them.
 *  - The rotations write the new z into a temp (t) and copy both results afterwards
 *    (ax = x; az = t;): combine then places the az shift after the ax copy, as in the original.
 *  - The spark products are inline (single-set temporaries, so sched1 keeps them next to their use).
 *  - The dead `c = ...` in the spark block is needed: it makes c live longer than ang, so cse keeps c
 *    (not ang) as the canonical register of `ang = c` in the rotation code.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct {
    int x, y, z;                /* 0x000 */
    short unkC, angE;           /* 0x00C */
    u8 pad10[0x176 - 0x10];
    short unk176;               /* 0x176 */
    u8 pad178[0x184 - 0x178];
    short unk184;               /* 0x184 */
    u8 pad186[0x2C0 - 0x186];
    int unk2C0, unk2C4, unk2C8, unk2CC;     /* 0x2C0 */
    u8 pad2D0[0x2E8 - 0x2D0];
    int unk2E8, unk2EC, unk2F0, unk2F4, unk2F8, unk2FC;   /* 0x2E8 */
    u8 pad300[0x324 - 0x300];
    int unk324, unk328, unk32C;  /* 0x324 */
    u8 pad330[0x350 - 0x330];
    int unk350;                 /* 0x350 */
    u8 pad354[0x400 - 0x354];
    int unk400;                 /* 0x400 */
    u8 pad404[0x410 - 0x404];
    u16 unk410, unk412;         /* 0x410 */
    u8 pad414[0x438 - 0x414];
    short unk438, unk43A, unk43C, unk43E, unk440, unk442, unk444; /* 0x438 */
    u8 pad446[0x45E - 0x446];
    short unk45E, unk460, unk462, unk464, unk466;   /* 0x45E */
    u8 pad468[0x478 - 0x468];
    short unk478;               /* 0x478 */
    u8 pad47A[0x482 - 0x47A];
    short unk482, unk484;       /* 0x482 */
    u8 pad486[0x492 - 0x486];
    short unk492, unk494;       /* 0x492 */
    u16 unk496;                 /* 0x496 */
    u8 pad498[0x4B0 - 0x498];
    u8 unk4B0, unk4B1, unk4B2, unk4B3;  /* 0x4B0 */
    u8 pad4B4[0x4BA - 0x4B4];
    u8 unk4BA;                  /* 0x4BA */
    u8 pad4BB[0x4C7 - 0x4BB];
    u8 unk4C7;                  /* 0x4C7 */
    u8 pad4C8[0x4D6 - 0x4C8];
    s8 unk4D6, unk4D7;          /* 0x4D6 */
    u8 pad4D8[0x4DC - 0x4D8];
    s8 unk4DC, unk4DD;          /* 0x4DC */
    u8 pad4DE[0x4E0 - 0x4DE];
    s8 unk4E0;                  /* 0x4E0 */
    u8 pad4E1[0x4E5 - 0x4E1];
    s8 unk4E5, unk4E6, unk4E7;  /* 0x4E5 */
    u8 pad4E8[0x4EE - 0x4E8];
    s8 unk4EE;                  /* 0x4EE */
    u8 pad4EF[0x4FB - 0x4EF];
    u8 unk4FB, unk4FC;          /* 0x4FB */
    u8 pad4FD[0x501 - 0x4FD];
    u8 unk501;                  /* 0x501 */
} Car;

typedef struct { u16 flags; u16 pad[3]; } Cell;

extern u16 gSinTable[];        /* sine table */
extern u16 *gCosTable;         /* cosine table */
extern int gRaceTime;
extern short gModeFlags;
extern short D_800B07E6;
extern s8 D_800B07FE;
extern short gEvent;
extern s8 *gRandomBytes;          /* random byte stream */
extern short gMode;
extern short gNumRacers;
extern short gNumCameras;
extern s8 D_800B0E32;
extern s8 D_800B0E38;
extern u32 D_800C3068[];
extern u8 D_800C356F;
extern s8 D_800C3585;
extern Cell gCourseFlags[][4];

extern void SpawnStreak(int, int, int, int, int, int, int, int, int, int, int);
extern void SetRacerRumble(Car *, int);
extern void PlaySound(int, int, int, int);
extern void PlaySoundAt(int, int, int, int, int, int, int);
extern void GetSteerSteps(Car *, int);
extern int SquareRoot0(int);
extern int ratan2(int, int);

extern int abs(int);
#define ABS(x) abs(x)
/* set one of two random-direction bits in the "hit" flags */
#define RF(c, A, B) ((c)->unk4DD |= (*gRandomBytes++ < 0) ? (A) : (B))

void CollideRacers(Car *a, Car *b) {
    int rel[2];
    short diff[2];
    short sv[2];
    u8 cnt[2];
    u8 flg[2];
    Car *p;
    Car *q;
    int x;
    int sz;
    int y;
    int z;
    int lenA;
    int lenB;
    u8 flag;
    int ang;
    int ax, az, bx, bz, t;
    int n;
    int c, s;
    short i;
    short old;

    if (a->unk4D6 != 0) return;
    if (b->unk4D6 != 0) return;
    if (a->unk4E7 != -1) return;
    if (b->unk4E7 != -1) return;
    if (a->unk4EE != -1) return;
    if (b->unk4EE != -1) return;

    x = (a->unk324 - b->unk324) >> 10;
    y = (a->unk328 - b->unk328) >> 10;
    z = (a->unk32C - b->unk32C) >> 10;
    y = x * x + y * y + z * z;
    if (gRaceTime != 0) {
        if (y < a->unk2CC) {
            a->unk2CC = y;
            a->unk2C0 = b->unk324 >> 5;
            a->unk2C4 = b->unk328 >> 5;
            a->unk2C8 = b->unk32C >> 5;
        }
        if (y < b->unk2CC) {
            b->unk2CC = y;
            b->unk2C0 = a->unk324 >> 5;
            b->unk2C4 = a->unk328 >> 5;
            b->unk2C8 = a->unk32C >> 5;
        }
    }
    if ((gEvent != 2 && !(gModeFlags & 9)) ||
        (a->unk4C7 == 0 && b->unk4C7 == 0 && (a->unk4D7 < gNumRacers || b->unk4D7 < gNumRacers))) {
        if ((u32)y < D_800C3068[a->unk4D7]) {
            D_800C3068[a->unk4D7] = y;
            a->unk4DC = b->unk4D7;
            if (y < 0x4000) a->unk501 = 1;
        }
        if ((u32)y < D_800C3068[b->unk4D7]) {
            D_800C3068[b->unk4D7] = y;
            b->unk4DC = a->unk4D7;
            if (y < 0x4000) b->unk501 = 1;
        }
    }
    if (a->unk4E6 != -1 && a->unk4B3 == 0) return;
    if (b->unk4E6 != -1 && b->unk4B3 == 0) return;

    flag = 0;
    lenA = (a->unk43A - a->unk438) * a->unk442 / 4096;
    lenB = (b->unk43A - b->unk438) * b->unk442 / 4096;
    if (a->y + a->unk43A * a->unk442 / 4096 < b->y + b->unk438 * b->unk442 / 4096) return;
    if (b->y + b->unk43A * b->unk442 / 4096 < a->y + a->unk438 * a->unk442 / 4096) return;
    if (a->unk2EC < b->unk2EC - lenB || b->unk2EC < a->unk2EC - lenA) flag = 1;
    lenB = a->unk176 * a->unk442 / 4096;
    lenB = (lenB + b->unk176 * b->unk442 / 4096) >> 3;
    lenA = ((a->x - b->x) >> 8) * ((a->x - b->x) >> 8) + ((a->z - b->z) >> 8) * ((a->z - b->z) >> 8);
    if (lenA < lenB * lenB) {
        if (flag) {
            SetRacerRumble(a, 200);
            SetRacerRumble(b, 200);
            a->unk350 -= 1000;
            b->unk350 -= 1000;
            sv[0] = a->unk2F8;
            sv[1] = b->unk2F8;
            y = a->unk2F8;
            a->unk2F8 = b->unk2F8;
            b->unk2F8 = y;
            if (a->y < b->y) {
                if (a->unk4BA) a->unk2F8 = sv[0];
                else a->unk2F8 -= (b->unk442 / 2 + 0x800) / 2;
                if (b->unk4E0) b->unk2F8 = sv[1];
                else b->unk2F8 += (a->unk442 / 2 + 0x800) * 0x600 / 4096;
            } else {
                if (b->unk4BA) b->unk2F8 = sv[1];
                else b->unk2F8 -= (a->unk442 / 2 + 0x800) / 2;
                if (a->unk4E0) a->unk2F8 = sv[0];
                else a->unk2F8 += (b->unk442 / 2 + 0x800) * 0x600 / 4096;
            }
            a->unk410 |= b->unk412;
            b->unk410 |= a->unk412;
            if (a->y < b->y) {
                p = a;
                q = b;
            } else {
                p = b;
                q = a;
            }
            RF(p, 4, 2);
            RF(q, 0x20, 0x10);
            q->unk466 = -0x1800;
            GetSteerSteps(q, 1);
            if (p->unk4C7 == 0 && q->unk4C7 == 0 && (p->unk4D7 < gNumRacers || q->unk4D7 < gNumRacers)) {
                if (gMode == 2 || gMode == 7 || (gModeFlags & 8)) {
                    old = q->unk440;
                    p->unk43C += 100;
                    q->unk43E += 100;
                    q->unk440 += 100;
                    p->unk4FC = 10;
                    p->unk444 = 100;
                    p->unk4B0 = 0;
                    q->unk444 = -100;
                    q->unk4FC = 10;
                    q->unk4B0 = 0;
                    if (old < 1000 && q->unk440 >= 1000) {
                        p->unk4FC = 16;
                        p->unk4B0 = 0;
                        p->unk4FB++;
                    }
                }
                if (gMode == 1) {
                    p->unk492++;
                    q->unk494++;
                    if (gModeFlags == 0 || gModeFlags == 2 || gModeFlags == 16) {
                        p->unk4FC = 15;
                        p->unk4B0 = 0;
                        p->unk444 = 1;
                        q->unk4FC = 15;
                        q->unk4B0 = 0;
                        q->unk444 = -1;
                    }
                }
            }
            a->unk4E5 = 1;
            b->unk4E5 = 1;
            PlaySoundAt(0x21, 0x1600, 0x60, (a->x + b->x) / 2, (a->y + b->y) / 2, (a->z + b->z) / 2, -1);
            if (D_800B07E6 != 0 && D_800C356F == 0) {
                if (a->unk496 & 0x20) D_800B07FE = a->unk4B2;
                else if (b->unk496 & 0x20) D_800B07FE = b->unk4B2;
            }
            if (D_800B07FE != -1) {
                if (gEvent == 3) {
                    gCourseFlags[D_800B0E38][D_800B0E32].flags |= 0x40;
                    PlaySound(0x24, 5000, 0x80, 0x80);
                }
                D_800C3585 = 8;
            }
        }
        if ((a->unk410 & b->unk412) || (b->unk410 & a->unk412)) {
            x = (b->x - a->x) >> 10;
            z = (b->z - a->z) >> 10;
            y = SquareRoot0(x * x + z * z) + 1;
            y *= 4;
            x = (x << 11) / y;
            z = (z << 11) / y;
            a->unk45E += -x / 2;
            a->unk462 += -z / 2;
            b->unk45E += x / 2;
            b->unk462 += z / 2;
            return;
        }
        c = ratan2((b->unk2F0 - a->unk2F0) >> 5, (a->unk2E8 - b->unk2E8) >> 5) & 0xFFF;
        ang = c;
        {
            int *rp = rel;
            int f0, f1, f2, f3;
            f0 = a->unk2F4;
            f1 = a->unk2FC;
            *rp++ = (-(f0 * (short)gSinTable[-((c - 0x400) & 0xFFF) & 0xFFF]) + f1 * (short)gCosTable[-((c - 0x400) & 0xFFF) & 0xFFF]) / 16384;
            f2 = b->unk2F4;
            f3 = b->unk2FC;
            *rp = (-(f2 * (short)gSinTable[-((c - 0x400) & 0xFFF) & 0xFFF]) + f3 * (short)gCosTable[-((c - 0x400) & 0xFFF) & 0xFFF]) / 16384;
        }
        y = -ang & 0xFFF;
        c = (short)gCosTable[y] >> 2;
        s = (short)gSinTable[y] >> 2;
        x = (a->unk2F4 * c + a->unk2FC * s) / 4096;
        t = (-a->unk2F4 * s + a->unk2FC * c) / 4096;
        ax = x;
        az = t;
        x = (b->unk2F4 * c + b->unk2FC * s) / 4096;
        bz = (-b->unk2F4 * s + b->unk2FC * c) / 4096;
        bx = x;
        if (ax < bx) {
            t = bx - ax;
            bx -= t;
            ax += t;
        } else if (bx < ax) {
            t = ax - bx;
            bx += t;
            ax -= t;
        }
        y = ang;
        c = (short)gCosTable[y] >> 2;
        s = (short)gSinTable[y] >> 2;
        x = (ax * c + az * s) / 4096;
        t = (-ax * s + az * c) / 4096;
        ax = x;
        az = t;
        x = (bx * c + bz * s) / 4096;
        z = (-bx * s + bz * c) / 4096;
        a->unk2F4 = ax;
        a->unk2FC = az;
        b->unk2F4 = x;
        b->unk2FC = z;
        a->unk410 |= b->unk412;
        b->unk410 |= a->unk412;
        y = (ang - 0x400) & 0xFFF;
        diff[0] = y - a->angE;
        if (diff[0] > 0x800) diff[0] -= 0x1000;
        else if (diff[0] < -0x800) diff[0] += 0x1000;
        y = (ang + 0x400) & 0xFFF;
        diff[1] = y - b->angE;
        if (diff[1] > 0x800) diff[1] -= 0x1000;
        else if (diff[1] < -0x800) diff[1] += 0x1000;
        cnt[0] = 0;
        cnt[1] = 0;
        ax = abs(rel[0]);
        n = abs(rel[1]);
        if (ax > n) cnt[0] = 1;
        else if (ax < n) cnt[1] = 1;
        ax = abs(diff[0]);
        n = abs(diff[1]);
        if (ax < n) cnt[0]++;
        else if (ax > n) cnt[1]++;
        if (a->unk400 > b->unk400) cnt[0]++;
        else if (a->unk400 < b->unk400) cnt[1]++;
        if (cnt[0] > cnt[1]) {
            p = a;
            q = b;
        } else if (cnt[0] < cnt[1]) {
            p = b;
            q = a;
        } else if (*gRandomBytes++ < 0) {
            p = a;
            q = b;
        } else {
            p = b;
            q = a;
        }
        y = 0;
        if (diff[0] > 0) {
            if (diff[0] < 0x400) y = ABS(0x200 - diff[0]) - 0x200;
            else if (diff[0] > 0x400) y = 0x200 - ABS(0x600 - diff[0]);
        } else if (diff[0] < 0) {
            if (diff[0] > -0x400) y = 0x200 - ABS(-0x200 - diff[0]);
            else if (diff[0] < -0x400) y = ABS(-0x600 - diff[0]) - 0x200;
        }
        if (a->unk482 == 0 && a->unk484 == 0 &&
            (gMode != 1 || a->unk4D7 >= gNumCameras || (a->unk496 & 1))) {
            a->unk482 = y / 16;
            a->unk484 = 8;
            flg[0] = 0;
        } else {
            flg[0] = 1;
        }
        y = 0;
        if (diff[1] > 0) {
            if (diff[1] < 0x400) y = ABS(0x200 - diff[1]) - 0x200;
            else if (diff[1] > 0x400) y = 0x200 - ABS(0x600 - diff[1]);
        } else if (diff[1] < 0) {
            if (diff[1] > -0x400) y = 0x200 - ABS(-0x200 - diff[1]);
            else if (diff[1] < -0x400) y = ABS(-0x600 - diff[1]) - 0x200;
        }
        if (b->unk482 == 0 && b->unk484 == 0 &&
            (gMode != 1 || b->unk4D7 >= gNumCameras || (b->unk496 & 1))) {
            b->unk482 = y / 16;
            b->unk484 = 8;
            flg[1] = 0;
        } else {
            flg[1] = 1;
        }
        y = ABS(rel[0] - rel[1]) >> 4;
        if (y > 0xFF) y = 0xFF;
        SetRacerRumble(a, y);
        SetRacerRumble(b, y);
        if (y > 0x80) y = 0x80;
        PlaySoundAt(0xC, 0x1600, y, (a->x + b->x) / 2, (a->y + b->y) / 2, (a->z + b->z) / 2, -1);
        if (p != 0 && q != 0) {
            if ((q == a && !flg[0]) || (q == b && !flg[1])) {
                y = ABS(rel[0] - rel[1]) >> 9;
                if (y == 0) y = 1;
                q->unk484 *= y;
                if (q->unk484 > 0x78) q->unk484 = 0x78;
                y >>= 1;
                if (y == 0) y = 1;
                q->unk482 *= y;
            }
            if ((gMode == 2 || gMode == 7 || (gModeFlags & 8)) && p->unk4C7 == 0 && q->unk4C7 == 0 &&
                (p->unk4D7 < gNumRacers || q->unk4D7 < gNumRacers)) {
                y = ABS(rel[0] - rel[1]) >> 5;
                if (y == 0) y = 1;
                old = q->unk440;
                p->unk43C += y;
                if (p->unk478 < y) p->unk478 = y;
                q->unk43E += y;
                q->unk440 += y;
                p->unk4FC = 10;
                p->unk4B0 = 0;
                p->unk444 = y;
                q->unk4FC = 10;
                q->unk444 = -y;
                q->unk4B0 = 0;
                if (y >= 150) {
                    p->unk4DD |= 1;
                    RF(q, 0x20, 0x10);
                }
                if (old < 1000 && q->unk440 >= 1000) {
                    p->unk4FC = 16;
                    p->unk4B0 = 0;
                    p->unk4FB++;
                }
            }
            if ((u8)*gRandomBytes++ < 16) {
                RF(p, 4, 2);
            }
            if ((u8)*gRandomBytes++ < 16) {
                RF(q, 0x20, 0x10);
            }
        }
        if (a->unk4D7 < gNumCameras || b->unk4D7 < gNumCameras) {
            y = (a->angE + diff[0]) & 0xFFF;
            x = a->x + (a->unk176 * (short)gSinTable[y] >> 9);
            sz = a->z + (a->unk176 * (short)gCosTable[y] >> 9);
            y = (b->angE + diff[1]) & 0xFFF;
            ax = b->x + (b->unk176 * (short)gSinTable[y] >> 9);
            az = b->z + (b->unk176 * (short)gCosTable[y] >> 9);
            c = b->unk176 * (short)gSinTable[y];   /* dead (see header) */
            y = (a->y + (a->unk184 << 5) + (b->y + (b->unk184 << 5))) / 2;
            x = (x + ax) / 2;
            sz = (sz + az) / 2;
            for (i = 0; i < 3; i++) {
                SpawnStreak(x, y, sz, *gRandomBytes++ * 2, *gRandomBytes++ * 2, *gRandomBytes++ * 2, 0x18, 0x10, 0xFF, 0x7F, 0);
            }
        }
        if (D_800B07E6 != 0 && D_800C356F == 0) {
            if (a->unk496 & 0x20) D_800B07FE = a->unk4B2;
            else if (b->unk496 & 0x20) D_800B07FE = b->unk4B2;
        }
        if (D_800B07FE != -1) {
            if (gEvent == 3) {
                gCourseFlags[D_800B0E38][D_800B0E32].flags |= 0x40;
                PlaySound(0x24, 5000, 0x80, 0x80);
            }
            D_800C3585 = 8;
        }
    } else {
        if (a->unk410 & b->unk412) a->unk410 -= b->unk412;
        if (b->unk410 & a->unk412) b->unk410 -= a->unk412;
    }
}

__asm__(".globl func_80040428\nfunc_80040428 = func_80040018 + 0x410");
