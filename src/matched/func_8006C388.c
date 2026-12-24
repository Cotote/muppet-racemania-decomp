#include "names.h"
/* verify-rodata: 0x80022FF8 */
/* UpdateRacerStates - per-frame update of the race-start countdown and of every racer's "special state"
 * effect (state byte at +0x4F1, values 1..24, one 24-entry jump table at 0x80022FF8).
 * First pass (while D_800B07F4 != -1): advances the global timer D_800B07F6 (capped at 300) and each racer's
 * timer at +0x468 by gTicks (boost-timer +0x48A, SetRacerRumble nudge), notes whole-second ticks under 5 s
 * (beep at the end), and when a timer reaches 300 ends the state: scales +0x448, maybe calls GetSteerSteps,
 * starts a colour fade (FADE) and sets the state to -1; when nothing is pending and the global timer hits 300
 * the countdown ends.  Second pass: per racer, a switch on the state runs the effect (colour cycling from
 * the D_800AC0F8 table, pulsing scales at +0x442, shadows via AddShadowQuad, particles via SpawnParticle,
 * sounds via PlaySoundAt, ...), then a random SetRacerRumble call while the state is still active.
 * Notes: the case-5 particle loop reuses the outer racer counter i (as in the original).
 * Matches byte-for-byte with: GCC 2.7.2 -O2 -G8, maspsx 2.56, GNU as -G0
 *   verify.py: EXACT UpdateRacerStates: all 8668 bytes identical at 0x8006C388, plus 96 bytes of rodata at 0x80022FF8
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct {
    int x;                    /* 0x000 */
    int y;
    int z;
    u16 pad00C;
    u16 ang;                  /* 0x00E */
    u8 pad010[0x176 - 0x010];
    short unk176;             /* 0x176 */
    u8 pad178[0x188 - 0x178];
    short unk188;             /* 0x188 */
    short unk18A;             /* 0x18A */
    u8 pad18C[0x1EC - 0x18C];
    u8 unk1EC[0x2E0 - 0x1EC]; /* 0x1EC */
    int unk2E0;               /* 0x2E0 */
    u8 pad2E4[0x2F4 - 0x2E4];
    int vx;                   /* 0x2F4 */
    int vy;
    int vz;
    int unk300;               /* 0x300 */
    int unk304;
    int unk308;
    int unk30C;
    int unk310;
    int unk314;
    int unk318;
    int unk31C;
    int pad320;
    int unk324;               /* 0x324 */
    int unk328;
    int unk32C;
    int unk330;               /* 0x330 */
    int pad334;
    int unk338;
    int pad33C;
    int unk340;               /* 0x340 */
    u8 pad344[0x354 - 0x344];
    int unk354;               /* 0x354 */
    u8 pad358[0x400 - 0x358];
    int unk400;               /* 0x400 */
    u8 pad404[0x414 - 0x404];
    short cur[3][2];          /* 0x414 */
    short src[3][2];          /* 0x420 */
    short tgt[3][2];          /* 0x42C */
    u8 pad438[0x440 - 0x438];
    short unk440;             /* 0x440 */
    short unk442;             /* 0x442 */
    u8 pad444[4];
    short unk448;             /* 0x448 */
    u8 pad44A[4];
    u16 unk44E;               /* 0x44E */
    u8 pad450[0x468 - 0x450];
    short timer;              /* 0x468 */
    u8 pad46A[0x482 - 0x46A];
    short unk482;             /* 0x482 */
    short unk484;             /* 0x484 */
    u8 pad486[4];
    short unk48A;             /* 0x48A */
    u8 pad48C[0x496 - 0x48C];
    u16 unk496;               /* 0x496 */
    u8 pad498[0x4A4 - 0x498];
    u8 unk4A4;                /* 0x4A4 */
    u8 unk4A5;
    u8 unk4A6;
    u8 unk4A7;
    u8 pad4A8[0x4D7 - 0x4A8];
    s8 unk4D7;                /* 0x4D7 */
    u8 pad4D8[0x4DD - 0x4D8];
    u8 unk4DD;                /* 0x4DD */
    u8 pad4DE[0x4F1 - 0x4DE];
    s8 state;                 /* 0x4F1 */
    u8 pad4F2[0x504 - 0x4F2];
} Player;

typedef struct { short a, b, c; } Col3;
typedef struct { u8 pad[4]; u16 a; u16 b; } Span;

extern short gSinTable[];
extern Col3 D_800AC0F8[];
extern short *gCosTable;
extern s8 D_800B07F4;
extern short D_800B07F6;
extern int gTicks;
extern int gGroundFace;
extern int gGroundY;
extern u8 *gRandomBytes;
extern short gNumExtraRacers;
extern short gMode;
extern short gNumRacers;
extern short gNumCameras;
extern Player gRacers[];
extern Span *gModelGroups[];
extern int gRotated;
extern int D_800DFD8C;
extern int D_800DFD90;

extern void QueryGround(int, int, int);
extern void SetRacerRumble(Player *, short);
extern void PlaySound(int, int, int, int);
extern void PlaySoundAt(int, int, int, int, int, int, int);
extern void GetSteerSteps(Player *, int, int);
extern int IsFarFromCameras(int, int, int, int);
extern void RotateOffset(int, int, int, void *);
extern void AddShadowQuad(int, int, int, int, int, int, int, int);
extern void SpawnParticle(int, int, int, int, int, int, int, int, int, int, u8, u8, u8, int, int, int);
extern int rand();
int abs(int);

#define SETCOL(p, ch, r, g, b)                                  \
    if ((r) != -1 && (g) != -1 && (b) != -1) {                  \
        (p)->tgt[0][ch] = (r);                                  \
        (p)->tgt[1][ch] = (g);                                  \
        (p)->tgt[2][ch] = (b);                                  \
        (p)->src[0][ch] = (p)->cur[0][ch];                      \
        (p)->src[1][ch] = (p)->cur[1][ch];                      \
        (p)->src[2][ch] = (p)->cur[2][ch];                      \
    }

#define FADE(p, R0, G0, B0, R1, G1, B1, N)                      \
    {                                                           \
        short r0_ = (R0), g0_ = (G0), b0_ = (B0);               \
        short r1_ = (R1), g1_ = (G1), b1_ = (B1);               \
        u8 n_ = (N);                                            \
        SETCOL(p, 0, r0_, g0_, b0_);                            \
        SETCOL(p, 1, r1_, g1_, b1_);                            \
        (p)->unk4A6 = 0;                                        \
        (p)->unk4A7 = n_;                                       \
    }

#define RNDCOL(p) { int i0 = (u8)(*gRandomBytes++ / 52); int i1 = (u8)(*gRandomBytes++ / 52);  FADE(p, D_800AC0F8[i0].a, D_800AC0F8[i0].b, D_800AC0F8[i0].c, D_800AC0F8[i1].a, D_800AC0F8[i1].b, D_800AC0F8[i1].c, 30); }

void UpdateRacerStates(void) {
    short old[7];
    Player *p;
    short i;
    short s;
    short t;
    u8 flag;
    s8 near;
    int x, y, z;
    int a;

    flag = 0;
    if (D_800B07F4 != -1) {
        old[6] = D_800B07F6;
        D_800B07F6 += gTicks;
        if (D_800B07F6 >= 300) {
            D_800B07F6 = 300;
        }
        t = D_800B07F6 / 60;
        if (t < 5 && (short)(old[6] / 60) < t) {
            flag = 1;
        }
        p = gRacers;
        s = 0;
        for (i = 0; i < gNumRacers + gNumExtraRacers; i++, p++) {
            old[i] = p->timer;
            p->timer += gTicks;
            if (p->state != -1 && !(p->unk496 & 1) && (p->unk44E & 0x200) && p->unk48A != 0) {
                p->timer += gTicks;
                SetRacerRumble(p, 200);
                p->unk48A -= gTicks;
                if (p->unk48A <= 0) {
                    p->unk48A = 0;
                }
            }
            t = p->timer / 60;
            if (t < 5 && (short)(old[i] / 60) < t) {
                flag = 1;
            }
            if (p->state != -1) {
                if (D_800B07F6 >= 300 || p->timer >= 300) {
                    a = p->unk400 >> 5;
                    if (a > 64) {
                        a = 64;
                    }
                    p->unk448 = p->unk448 * a / 64;
                    if (gMode == 1 && p->unk4D7 < gNumCameras && !(p->unk496 & 1)) {
                        p->unk482 = -p->unk448;
                        GetSteerSteps(p, 0, a);
                    } else {
                        p->unk484 = 8;
                        p->unk482 = p->unk448;
                    }
                    s = 0x1000;
                    if (p->unk440 >= 1000) {
                        s = 0x400;
                    }
                    FADE(p, s, s, s, 0x1000, 0x1000, 0x1000, 60);
                    p->state = -1;
                    p->unk354 = 0;
                } else {
                    s = 1;
                }
            }
        }
    }
    if (s == 0 && D_800B07F6 == 300) {
        D_800B07F4 = -1;
    }
    if (D_800B07F4 != -1) {
        if (D_800B07F4 == 9) {
            t = (D_800B07F6 - 30) / 75;
            if (t > 0 && (old[6] - 30) / 75 < t) {
                PlaySound(0x57, 0x1400, 0xA0, 0xA0);
            }
        }
        p = gRacers;
        for (i = 0; i < gNumRacers + gNumExtraRacers; i++, p++) {
            near = IsFarFromCameras(p->x >> 5, p->y >> 5, p->z >> 5, 10000) == 0;
            switch (p->state) {
            case 3:
                p->unk300 += gTicks;
                if (p->unk304 < p->unk300) {
                    p->unk300 = 0;
                    p->unk304 = (*gRandomBytes++ >> 4) + 8;
                    p->unk308 = (p->unk308 + 1) & 1;
                    if (p->unk308 == 0) {
                        p->unk354 = 0;
                        FADE(p, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 15);
                    } else {
                        p->unk354 |= 0x600D;
                        FADE(p, 0x4000, 0x4000, 0x4000, 0x4000, 0x4000, 0x4000, 7);
                        PlaySoundAt(0x53, 0x1600, 0xA0, p->x, p->y, p->z, -1);
                    }
                }
                break;
            case 18:
                if (old[i] / 16 < p->timer / 16) {
                    RNDCOL(p);
                }
                break;
            case 15:
                if ((short)(old[i] / 61) < (short)(p->timer / 61)) {
                    short a2;
                    int k;
                    a2 = (s8)*gRandomBytes++ * 4 + 0x400;
                    t = a2;
                    if ((s8)*gRandomBytes++ < 0) {
                        t = -a2;
                    }
                    k = (u16)(p->ang + t) & 0xFFF;
                    p->unk300 = p->unk324 + (gSinTable[k] * p->unk176 * 3 >> 10);
                    p->unk304 = p->unk328;
                    p->unk308 = p->unk32C + (gCosTable[k] * p->unk176 * 3 >> 10);
                    QueryGround(p->unk300, p->unk31C, p->unk308);
                    if (gGroundFace != 0) {
                        p->unk304 = gGroundY;
                    }
                    p->unk30C = 0;
                    p->unk310 = ((s8)*gRandomBytes++ * 2) & 0xFFF;
                    p->unk314 = (s8)*gRandomBytes++ / 4;
                    p->unk318 = gGroundFace;
                    if (*gRandomBytes++ < 0x40) {
                        p->unk4DD |= 8;
                    }
                }
                {
                    a = (short)(p->timer % 61);
                    if (a >= 8) {
                        a = 61 - a;
                        if (a > 8) {
                            a = 8;
                        }
                    }
                    p->unk30C = a * 16;
                }
                p->unk310 = (p->unk310 + p->unk314) & 0xFFF;
                if (p->unk318 != 0) {
                    AddShadowQuad(p->unk300, p->unk304, p->unk308, p->unk318, 3, p->unk30C, 0x80, 0);
                }
                break;
            case 17:
            case 22:
                p->unk300 -= gTicks;
                if (p->unk300 <= 0) {
                    if (p->state == 22) {
                        s = 30;
                        if ((s8)*gRandomBytes++ < 0) {
                            s = 29;
                        }
                    } else {
                        s = 22;
                    }
                    RotateOffset(0, -p->unk18A, p->unk18A, p->unk1EC);
                    SpawnParticle(p->unk324 + gRotated, p->unk328 + D_800DFD8C, p->unk32C + D_800DFD90,
                                  p->vx / 2 + (s8)*gRandomBytes++, p->vy / 2 - (*gRandomBytes++ >> 2),
                                  p->vz / 2 + (s8)*gRandomBytes++, -16, (s8)*gRandomBytes++ & 0xFFF, 0, s,
                                  0x80, 0x80, 0x80, 0x20, 0x20, 0x30);
                    p->unk300 = (*gRandomBytes++ >> 4) + 15;
                }
                if (p->state == 17) {
                    if (*gRandomBytes++ < 8) {
                        PlaySoundAt(0x58, 0x1400, 0xA0, p->x, p->y, p->z, -1);
                    }
                }
                break;
            case 1:
                if (old[i] / 16 < p->timer / 16) {
                    RNDCOL(p);
                }
                if (near) {
                    short sz = (s8)*gRandomBytes++ / 8 + 0x20;
                    SpawnParticle(p->unk330 + ((s8)*gRandomBytes++ << 5), p->unk338 - rand() / 2,
                                  p->unk340 + ((s8)*gRandomBytes++ << 5), 0, -*gRandomBytes++, 0, -32,
                                  *gRandomBytes++ * 16, (s8)*gRandomBytes++ / 2, 0x17,
                                  (s8)*gRandomBytes++ / 2 + 0x60, (s8)*gRandomBytes++ / 2 + 0x60,
                                  (s8)*gRandomBytes++ / 2 + 0x60, sz, sz, 0x10);
                }
                t = gTicks;
                do {
                    p->unk308 += (p->unk30C - p->unk442) / 64;
                    p->unk442 += p->unk308;
                    if (p->unk442 < 0) {
                        p->unk442 = 0;
                        p->unk308 = 0;
                    }
                } while (--t != 0);
                break;
            case 9:
                {int v = p->timer / 16;
                if (old[i] / 16 < v) {
                    if (v & 1) {
                        FADE(p, 0x400, 0x400, 0x2000, 0x2000, 0x400, 0x400, 15);
                    } else {
                        FADE(p, 0x2000, 0x400, 0x400, 0x400, 0x400, 0x2000, 15);
                    }
                }}
                break;
            case 13:
            case 24:
                {short w = p->timer;
                if (w >= 32) {
                    t = 300 - w;
                    if (t > 32) {
                        t = 32;
                    }
                } else {
                    t = w;
                }}
                p->unk442 = (64 - t * 3 / 2) << 6;
                if (p->state == 24) {
                    if (*gRandomBytes++ < 0x20) {
                        a = -0x55;
                        if ((s8)*gRandomBytes++ < 0) {
                            a = 0x55;
                        }
                        if (abs(p->unk482) < abs(a)) {
                            p->unk482 = a;
                            p->unk484 = (*gRandomBytes++ >> 4) + 8;
                        }
                    }
                }
                break;
            case 7:
                {short w = p->timer;
                if (w >= 32) {
                    t = 300 - w;
                    if (t > 16) {
                        t = 16;
                    }
                    t *= 2;
                } else {
                    t = w;
                }}
                p->unk442 = (32 - t) * 128;
                {short w = p->timer;
                if (w >= 16) {
                    t = 300 - w;
                    if (t > 8) {
                        t = 8;
                    } else {
                        p->unk354 = 0x40200C;
                    }
                    t *= 2;
                } else {
                    t = w;
                }}
                p->unk30C = t << 5;
                if (p->timer >= 151) {
                    p->unk30C = 0xFFF - p->unk30C;
                }
                AddShadowQuad(p->x, p->unk31C, p->z, p->unk2E0, (short)(p->unk176 / 48), t * 8, 0xFF, 1);
                if (near) {
                    if (*gRandomBytes++ < 0x40) {
                        if ((s8)*gRandomBytes++ < 0) {
                            short sz = (*gRandomBytes++ >> 2) + 0x20;
                            SpawnParticle(p->x + (s8)*gRandomBytes++ * 8, p->y, p->z + (s8)*gRandomBytes++ * 8,
                                          (s8)*gRandomBytes++, -*gRandomBytes++, (s8)*gRandomBytes++, 8,
                                          *gRandomBytes++ * 16, (s8)*gRandomBytes++ / 2, 2, 0x80, 0x60, 0x40,
                                          sz, sz, 0x18);
                        } else {
                            gRandomBytes++;
                            if (*gRandomBytes++ < 0x80) {
                                x = 0x17;
                                y = 0x2F;
                                t = 0x1C;
                            } else {
                                x = 0x20;
                                y = 0x10;
                                t = 0x1B;
                            }
                            SpawnParticle(p->x + (s8)*gRandomBytes++ * 2, p->y, p->z + (s8)*gRandomBytes++ * 2,
                                          (s8)*gRandomBytes++ * 2, -0x200 - *gRandomBytes++, (s8)*gRandomBytes++ * 2, 0x20,
                                          *gRandomBytes++ * 16, (s8)*gRandomBytes++ / 2, t, 0x80, 0x80, 0x80,
                                          (short)(x * 2), (short)(y * 2), 0x20);
                        }
                    }
                }
                break;
            case 16:
                t = p->timer;
                if (t >= 32) {
                    p->unk300 = 300 - t;
                    if (p->unk300 > 32) {
                        p->unk300 = 32;
                    }
                } else {
                    p->unk300 = t;
                }
                { int q = p->unk188 + p->unk18A; int r = p->unk300 * 6; p->unk304 = q * r / 128; }
                break;
            case 10:
                if (near) {
                    if (*gRandomBytes++ < 0x40) {
                        short sz = *gRandomBytes++ >> 1;
                        sz |= 0x80;
                        SpawnParticle(p->unk324 + ((s8)*gRandomBytes++ << 5), p->unk328 + ((s8)*gRandomBytes++ << 5),
                                      p->unk32C + ((s8)*gRandomBytes++ << 5), 0, 0, 0, 0,
                                      *gRandomBytes++ * 16, (s8)*gRandomBytes++ / 2, 0x14, 0x80, 0x80, 0x80,
                                      sz, sz, 0x30);
                    }
                    if (*gRandomBytes++ < 0x10) {
                        short sz = *gRandomBytes++ >> 2;
                        sz |= 0x40;
                        SpawnParticle(p->unk324 + ((s8)*gRandomBytes++ << 5), p->unk328 + ((s8)*gRandomBytes++ << 5),
                                      p->unk32C + ((s8)*gRandomBytes++ << 5), (s8)*gRandomBytes++ * 4,
                                      -0x100 - *gRandomBytes++ * 2, (s8)*gRandomBytes++ * 4, 0x20,
                                      *gRandomBytes++ * 16, (s8)*gRandomBytes++ / 2, 9, 0x80, 0x80, 0x80,
                                      sz, sz, 0x18);
                    }
                }
                break;
            case 4:
            case 19:
            case 20:
            case 23:
                {short w = p->timer;
                if (w >= 16) {
                    t = 300 - w;
                    if (t > 16) {
                        t = 16;
                    } else {
                        p->unk354 = 0x200C;
                    }
                } else {
                    t = w;
                }}
                p->unk442 = (16 - t) * 256;
                p->unk300 = t;
                {

                    if (p->state == 4) {
                        a = 4;
                    } else {
                        a = 3;
                        if (p->state == 23) {
                            a = 6;
                        }
                    }
                    AddShadowQuad(p->x, p->unk31C, p->z, p->unk2E0, a, p->unk300 * 8, 0x80, 0);
                }
                if (p->state == 4 && near) {
                    if (*gRandomBytes++ < 0x20) {
                        short sz = (*gRandomBytes++ >> 2) + 0x20;
                        SpawnParticle(p->unk324 + (s8)*gRandomBytes++ * 4,
                                      p->unk328 - *gRandomBytes++ * 4 - *gRandomBytes++ * 4,
                                      p->unk32C + (s8)*gRandomBytes++ * 4, (s8)*gRandomBytes++, -*gRandomBytes++,
                                      (s8)*gRandomBytes++, -16, *gRandomBytes++ * 16, (s8)*gRandomBytes++ / 2, 0x14,
                                      0, 0x60, 0, sz, sz, 0x20);
                    }
                }
                break;
            case 12:
                {short w = p->timer;
                if (w >= 16) {
                    t = 300 - w;
                    if (t > 16) {
                        t = 16;
                    }
                } else {
                    t = w;
                }}
                p->unk310 = t * 8;
                AddShadowQuad(p->unk300, p->unk304, p->unk308, p->unk30C, 5, 0x80, p->unk310, 2);
                break;
            case 5:
                if (*gRandomBytes++ < 0x20) {
                    a = -0x55;
                    if ((s8)*gRandomBytes++ < 0) {
                        a = 0x55;
                    }
                    if (abs(p->unk482) < abs(a)) {
                        p->unk482 = a;
                        p->unk484 = (*gRandomBytes++ >> 3) + 0x10;
                        if (near) {
                            x = p->unk324 + ((s8)*gRandomBytes++ << 5);
                            y = p->unk328 + ((s8)*gRandomBytes++ << 5);
                            z = p->unk32C + ((s8)*gRandomBytes++ << 5);
                            for (i = 0; i < 7; i++) {
                                short tw;
                                int r, g, b;
                                if (i < 2) {
                                    s = 0xD;
                                    b = 0x80;
                                    g = 0x80;
                                    r = 0x80;
                                    t = *gRandomBytes++ * 16;
                                    tw = (s8)*gRandomBytes++ / 2;
                                } else {
                                    s = 0xC;
                                    r = 0xC0;
                                    tw = 0;
                                    t = 0;
                                    b = 0;
                                    g = 0;
                                }
                                SpawnParticle(x, y, z, (s8)*gRandomBytes++, (s8)*gRandomBytes++, (s8)*gRandomBytes++, 8,
                                              t, tw, s, r, g, b, 0x30, 0x30, 0x18);
                            }
                        }
                        PlaySoundAt(0x18, 0x1538, 0x70, p->x, p->y, p->z, -1);
                    }
                }
                break;
            case 8:
                if (p->unk4A4 != 0xFF && p->unk4A5 != 0xFF) {
                    Span *s1 = gModelGroups[p->unk4A4];
                    Span *s2 = gModelGroups[p->unk4A5];
                    short v, w;
                    t = s1->b - s1->a;
                    w = s2->b - s2->a;
                    a = (t + w) * 4;
                    w = p->timer;
                    if (w >= a) {
                        v = 300 - w;
                        if (v > a) {
                            v = a;
                        }
                    } else {
                        v = w;
                    }
                    { int X; v = (short)(a - v) / 4; X = v;
                    { short m = v; if (t < X) m = t; p->unk300 = m; }
                    if (t < X) {
                        p->unk304 = X - t;
                    } else {
                        p->unk304 = 0;
                    }
                    if (v != 0 && near) {
                        short sz = (s8)*gRandomBytes++ / 4 + 0x40;
                        SpawnParticle(p->unk330 + ((s8)*gRandomBytes++ << 6), p->unk338 + ((s8)*gRandomBytes++ << 6),
                                      p->unk340 + ((s8)*gRandomBytes++ << 6), 0, 0, 0, 0,
                                      *gRandomBytes++ * 16, (s8)*gRandomBytes++ / 2, 0x17,
                                      (s8)*gRandomBytes++ / 2 + 0x60, (s8)*gRandomBytes++ / 2 + 0x60,
                                      (s8)*gRandomBytes++ / 2 + 0x60, sz, sz, 0x10);
                    }}
                } else {
                    p->unk300 = -1;
                    p->unk304 = -1;
                }
                break;
            }
            if (p->state != -1) {
                SetRacerRumble(p, (s8)*gRandomBytes++ / 2 + 0x80);
            }
        }
    }
    if (flag) {
        PlaySound(0x23, 0x157C, 0x80, 0x80);
    }
}
