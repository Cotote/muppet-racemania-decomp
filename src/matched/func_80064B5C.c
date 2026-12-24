/* verify-rodata: 0x80022E50 */
#include "common.h"
/* UpdateRacer - per-frame racer (Player, 0x504 bytes) control/physics update.
 * Pad bits -> boost/fire/item actions (PlayWheelSound/8006B828/80090424), steering (f472, yaw at +0xE, heading
 * assist toward checkpoint/target via ratan2), engine/skid/drift sounds (PlaySoundAt), lateral and
 * longitudinal velocity integration over gTicks sub-steps (sin/cos tables gSinTable/gCosTable), ride
 * height (switch on f4C8), wheel spin, suspension/tilt smoothing, finish detection and timers.
 * Two jump tables: 0x80022E50 ((s8)(f173-1), 64 entries) and 0x80022F50 (f4F3, 15 entries).
 * Notes: generic temps by role (t/s0, i/s2, u/s3, lat/lon/acc/hd/neg = a3/a2/a1/a0/v1 in the target);
 * rotations written `-(x * s) + z * c` (gives the original mult order); smoothing divisor is a short
 * variable (real div); the 4D4 retry loop is a goto loop.
 * STATUS: EXACT. `f3B4 += t / 2` must be a division: with `>> 1` the code is the same but the frame is 8 bytes smaller
 * (GCC leaves an unused stack slot for the sign fix it later drops).
 */


typedef struct { int x, y, z, w; } V4;

typedef struct {
    short pad0;
    u16 f2;          /* 0x32 */
    short f4;        /* 0x34 */
    short f6;        /* 0x36 */
    short pad8;
    u16 fA;          /* 0x3A */
    u8 padC[0x2C - 0xC];
} Wheel;

typedef struct {
    int x, y, z;              /* 0x000 */
    short pad00C;
    short ang;                /* 0x00E */
    u8 pad010[0x30 - 0x10];
    Wheel w[4];               /* 0x030 */
    u8 pad0E0[0x170 - 0x0E0];
    u8 f170;                  /* 0x170 */
    u8 f171;
    u8 pad172;
    s8 f173;
    u8 f174;
    u8 pad175[3];
    short f178;               /* 0x178 */
    short f17A;
    short f17C;
    short f17E;
    short f180;
    short pad182;
    short f184;               /* 0x184 */
    u8 pad186[0x2C0 - 0x186];
    int f2C0;                 /* 0x2C0 */
    int pad2C4;
    int f2C8;                 /* 0x2C8 */
    u8 pad2CC[0x2DC - 0x2CC];
    V4 *f2DC;                 /* 0x2DC */
    u8 pad2E0[0x2E8 - 0x2E0];
    int f2E8;                 /* 0x2E8 */
    int f2EC;
    int f2F0;
    int vx;                   /* 0x2F4 */
    int vy;                   /* 0x2F8 */
    int vz;                   /* 0x2FC */
    int f300;                 /* 0x300 */
    int f304;
    int f308;
    u8 pad30C[0x320 - 0x30C];
    int f320;                 /* 0x320 */
    int f324;
    int pad328;
    int f32C;                 /* 0x32C */
    u8 pad330[0x338 - 0x330];
    int f338;                 /* 0x338 */
    u8 pad33C[0x348 - 0x33C];
    int f348;                 /* 0x348 */
    int f34C;
    int f350;
    int f354;                 /* 0x354 */
    int f358;
    u8 pad35C[0x388 - 0x35C];
    int f388;                 /* 0x388 */
    int f38C;
    int f390;                 /* 0x390 */
    int f394;
    int f398;
    int pad39C;
    int f3A0;                 /* 0x3A0 */
    int f3A4;
    int f3A8;
    int f3AC;
    int f3B0;
    int f3B4;
    int pad3B8;
    int f3BC;                 /* 0x3BC */
    int f3C0;
    int f3C4;
    int f3C8;
    int f3CC;
    int pad3D0[2];
    int f3D8;                 /* 0x3D8 */
    u8 pad3DC[0x3E8 - 0x3DC];
    int f3E8;                 /* 0x3E8 */
    int f3EC;
    int f3F0;
    u8 pad3F4[0x400 - 0x3F4];
    int f400;                 /* 0x400 */
    int f404;
    int f408;
    int f40C;
    u8 pad410[4];
    short cur[3][2];          /* 0x414 */
    short src[3][2];          /* 0x420 */
    short tgt[3][2];          /* 0x42C */
    u8 pad438[0x43E - 0x438];
    short f43E;               /* 0x43E */
    short f440;
    short f442;
    short pad444;
    short f446;               /* 0x446 */
    short f448;
    short f44A;
    short f44C;
    u16 f44E;                 /* 0x44E */
    u8 pad450[4];
    short f454;               /* 0x454 */
    short f456;
    short f458;
    short f45A;
    short f45C;
    short f45E;
    short f460;
    short f462;
    u8 pad464[4];
    short f468;               /* 0x468 */
    u8 pad46A[0x472 - 0x46A];
    short f472;               /* 0x472 */
    short f474;
    short f476;
    short pad478;
    short f47A;               /* 0x47A */
    short f47C;
    short f47E;
    short f480;
    short f482;
    short f484;
    short f486;
    short pad488;
    short f48A;               /* 0x48A */
    short f48C;
    u8 pad48E[0x496 - 0x48E];
    u16 f496;                 /* 0x496 */
    short f498;
    short f49A;
    short f49C;
    short f49E;
    u8 pad4A0[0x4A6 - 0x4A0];
    u8 f4A6;                  /* 0x4A6 */
    u8 f4A7;
    u8 pad4A8[2];
    u8 f4AA;                  /* 0x4AA */
    u8 f4AB;
    u8 pad4AC[3];
    u8 f4AF;                  /* 0x4AF */
    u8 f4B0;
    u8 f4B1;
    u8 f4B2;
    u8 f4B3;
    u8 pad4B4;
    u8 f4B5;                  /* 0x4B5 */
    u8 pad4B6[2];
    u8 f4B8;                  /* 0x4B8 */
    s8 f4B9;
    u8 f4BA;
    u8 pad4BB[3];
    u8 f4BE;                  /* 0x4BE */
    u8 f4BF;
    u8 pad4C0[3];
    u8 f4C3;                  /* 0x4C3 */
    u8 f4C4;
    u8 pad4C5[2];
    u8 f4C7;                  /* 0x4C7 */
    u8 f4C8;
    u8 f4C9;
    u8 pad4CA[2];
    s8 f4CC;                  /* 0x4CC */
    s8 f4CD;
    s8 f4CE;
    s8 f4CF;
    s8 f4D0[2][2];            /* 0x4D0 */
    s8 f4D4[2];               /* 0x4D4 */
    s8 f4D6;                  /* 0x4D6 */
    s8 f4D7;
    s8 f4D8;
    s8 pad4D9;
    s8 f4DA;                  /* 0x4DA */
    u8 pad4DB[2];
    s8 f4DD;                  /* 0x4DD */
    s8 f4DE;
    u8 pad4DF;
    s8 f4E0;                  /* 0x4E0 */
    s8 f4E1;
    s8 f4E2;
    u8 pad4E3[3];
    s8 f4E6;                  /* 0x4E6 */
    s8 f4E7;
    s8 f4E8;
    s8 f4E9;
    u8 pad4EA[3];
    s8 f4ED;                  /* 0x4ED */
    s8 f4EE;
    u8 pad4EF;
    u8 f4F0;                  /* 0x4F0 */
    s8 f4F1;
    s8 f4F2;
    s8 f4F3;
    u8 pad4F4[2];
    s8 f4F6;                  /* 0x4F6 */
    s8 f4F7;
    u8 pad4F8;
    s8 f4F9;                  /* 0x4F9 */
    s8 f4FA;
    u8 pad4FB;
    s8 f4FC;                  /* 0x4FC */
    s8 f4FD;
    s8 f4FE;
    u8 pad4FF[0x503 - 0x4FF];
    s8 f503;                  /* 0x503 */
} Player;

typedef struct { int x, y, z; u8 pad[0x70 - 12]; } CP;
typedef struct { u8 pad[6]; short f6; short f8; short fA; short fC; u8 pad2[0x174 - 14]; } Kart;
typedef struct { u8 a, b, c, d; u8 pad[4]; } Grip;
typedef struct { s8 a; u8 pad[0x13]; } Wpn;
typedef struct { short a; u8 pad[0x22]; } Path;
typedef struct { int x; int y; int z; int w; } Node;

extern short gSinTable[];
extern u8 D_800AC178[];
extern Wpn D_800AC231[];
extern Grip D_800ACCF0[];
extern int D_800ACF30[];
extern short *gCosTable;
extern short D_800B077C[];
extern u16 gModeFlags;
extern short D_800B07E6;
extern s8 D_800B07F4;
extern short D_800B07F8;
extern int gRaceTime;
extern Node *gPathNodes;
extern int gTicks;
extern u16 D_800B0B20;
extern short gEvent;
extern u8 *gRandomBytes;
extern u8 D_800B0BD2;
extern Path *gPathSegments;
extern int gCountdown;
extern s8 gSplitScreen;
extern short gMode;
extern int gFrameCount;
extern short gNumLaps;
extern short gNumCameras;
extern s8 D_800B0E38;
extern u16 D_800B0F3C;
extern int gCourse;
extern Player gRacers[];
extern CP D_800C4F68[];
extern s8 D_800D15C7[][0x2C];
extern u16 *gLevelSections[];
extern int gRankOrder;
extern Kart D_800D9130[];
extern s8 D_800E0392[];
extern s8 D_800E039A;

s8 D_800B0EC4;

extern void UpdateRacerGround(Player *);
extern void SetRacerRumble(Player *, short);
extern void PlaySound(int, int, int, int);
extern void SnapRacerToPad(Player *);
extern void UpdateWarp(Player *);
extern void HoldRacerAtPoint(Player *);
extern void UpdateLaunchPad(Player *);
extern void FindTrackEdge(Player *);
extern void UpdateSpinningRings(Player *);
extern void UpdateJumpRamps(Player *);
extern void PlayWheelSound(Player *, short);
extern void StepSprings(int *, int, short, short);
extern void UseItem(Player *);
extern void UpdateRacerSegment(Player *);
extern void PickRacerTarget(Player *);
extern void PlaySoundAt(short, int, int, int, int, int, int);
extern void UpdateRaceProgress(Player *);
extern void WalkPathForward(short, short, int);
extern void WalkPathBack(short, short, int);
extern void UpdateFlyCamera(Player *);
extern void InitAiModes(Player *, int);
extern int SquareRoot0(int);
extern int ratan2(int, int);
int abs(int);

#define PITCH(p) ((p)->f4C8 ? 0xFA0 : 0x157C)

void UpdateRacer(Player *p, short buttons, short arg2)
{
    u8 sv[2];
    int t, u;
    short i, j, sk;
    int best, h;
    short c3;
    s8 c, x;
    short a2;
    int sp28, sp30, sp38, sp40, sp48, sp50, sp58;
    s8 sp60, sp68, sp70, sp78;
    short sp80;
    short fp;
    int sx, sz;
    int lat, lon;
    int sinv, cosv;
    int top, t0, mid, s6, s5, s7, hd, ang, acc;
    int ex, ez, dlat, dlon, neg, half;

    if (gMode == 0x12) {
        buttons = 0;
    }
    p->f44E = buttons;
    D_800B0EC4 = 0;
    if (!(p->f496 & 1) && gCountdown > 0 && gCountdown < D_800B07F8 && gMode == 1) {
        p->f4B8 += gTicks;
        if (p->f4B8 > 60) {
            p->f4B8 = 60;
        }
        i = buttons & 0xF000;
        if (i != 0) {
            if (i == D_800B077C[p->f4DA]) {
                if (p->f4D8 == 0) {
                    SetRacerRumble(p, 200);
                    p->f446 += (p->f4B8 < 30) ? 2 : 1;
                    p->f4DE = 60;
                    do {
                        i = *gRandomBytes++ >> 6;
                    } while (i == p->f4DA);
                    p->f4DA = i;
                    p->f4B8 = 0;
                }
            } else if (p->f4D8 == 0) {
                if (--p->f446 < 0) {
                    p->f446 = 0;
                }
            }
            p->f4D8 = 1;
        } else {
            p->f4D8 = 0;
        }
    }
    p->f4DE -= gTicks;
    if (p->f4DE < 0) {
        p->f4DE = 0;
    }
    if (p->f4D7 < gNumCameras && gMode != 0x10) {
        switch (p->f173) {
        case 1:
        default:
            c3 = 2; a2 = 0x1400;
            break;
        case 2:
            c3 = 1; a2 = 0x1400;
            break;
        case 4:
            c3 = 3; a2 = 0x1400;
            break;
        case 8:
            c3 = 5; a2 = 0x1400;
            break;
        case 16:
            c3 = 6; a2 = 0x1401;
            break;
        case 32:
            c3 = 7; a2 = 0x1400;
            break;
        case 64:
            c3 = 6; a2 = 0x13FF;
            break;
        }
        t = a2 + abs(p->f480 * 8);
        if (p->f4E0 == 0 && p->f4AA != 0) {
            t += 0x80;
        }
        t += (p->f4DE << 10) / 60;
        t += (s8)*gRandomBytes++ / 2;
        if (a2 == 0x1401) {
            t = t * 10 / 16;
        } else if (a2 == 0x13FF) {
            t /= 2;
        }
        if (p->f4C8 != 0) {
            t /= 2;
        }
        PlaySoundAt(c3, t, 0x60, p->x, p->y, p->z, p->f4D7);
        if (p->f4E0 != 0 && p->f171 != 0) {
            t = p->f400 >> 5;
            if (t > 64) {
                t = 64;
            }
            PlaySoundAt(0x1B, PITCH(p), t * 7 / 4, p->x, p->y, p->z, p->f4D7 + 2);
        }
    }
    if (p->f4D7 < gNumCameras) {
        p->f4F2 = p->f4D7;
    } else if (gNumCameras >= 2) {
        u = (D_800C4F68[0].x - p->x) >> 9;
        hd = (D_800C4F68[0].y - p->y) >> 9;
        acc = (D_800C4F68[0].z - p->z) >> 9;
        p->f4F2 = 0;
        best = u * u + hd * hd + acc * acc;
        for (i = 1; i < gNumCameras; i++) {
            u = (D_800C4F68[i].x - p->x) >> 9;
            hd = (D_800C4F68[i].y - p->y) >> 9;
            acc = (D_800C4F68[i].z - p->z) >> 9;
            t = u * u + hd * hd + acc * acc;
            if (t < best) {
                p->f4F2 = i;
            }
        }
    } else {
        p->f4F2 = 0;
    }
    if (D_800B0BD2 == 0 && p->f4C7 == 0 && p->f4D7 < gNumCameras && gEvent != 3 && gMode != 0x12 && gCourse != 0x1E) {
        if (gMode == 1) {
            if (buttons & 1) {
                if (!(p->f4F9 & 0x80)) {
                    p->f4F9 = ((p->f4F9 + 1) & 1) | 0x80;
                    PlaySound(0xF, 0x1800, 0x60, 0x60);
                }
            } else {
                p->f4F9 &= 0x7F;
            }
        }
        if (gRaceTime > 300) {
            if ((p->f44E & 0x1000) && p->f4D6 == 0 && (p->f4E6 == -1 || p->f4B3 != 0)) {
                if (p->f4FD == 0) {
                    PickRacerTarget(p);
                    p->f4FD = 1;
                }
            } else {
                p->f4FD = 0;
                p->f4FE = -1;
            }
        }
    }
    if (p->f2DC != 0 && gCountdown == 0) {
        i = 11;
        do {
            p->f2DC[i] = p->f2DC[i - 1];
        } while (--i > 0);
        p->f2DC[0].x = p->x;
        p->f2DC[0].y = p->y;
        p->f2DC[0].z = p->z;
        p->f2DC[0].w = gTicks;
    }
    u = p->f2E8 - p->x;
    acc = p->f2F0 - p->z;
    p->f400 = SquareRoot0(u * u + acc * acc) / gTicks;
    if (p->f4D6 != 0) {
        {
            int k = p->f48A;
            if (k <= 32) {
                p->f442 = 0x1000 - (k << 7);
            } else if (k >= 0x184) {
                p->f442 = (k - 0x184) << 7;
            } else {
                p->f442 = 0;
            }
        }
        p->f482 = 0;
        p->f484 = 0;
        SetRacerRumble(p, 200);
        if (p->f4D6 < 3) {
            p->f48A -= gTicks;
            if (p->f48A <= 0) {
                p->f48A = 0;
                p->f4D6 = 3;
            }
        }
        UpdateFlyCamera(p);
    } else if (p->f4E6 == -1 || p->f4B3 != 0) {
        if (p->f4E7 == -1 && p->f4F1 == -1 && p->f4EE == -1) {
            if (p->f442 < 0x1000) {
                p->f442 += gTicks << 7;
                if (p->f442 > 0x1000) {
                    p->f442 = 0x1000;
                }
            } else if (p->f442 > 0x1000) {
                p->f442 -= gTicks << 7;
                if (p->f442 < 0x1000) {
                    p->f442 = 0x1000;
                }
            }
        }
    }
    if (gCountdown != 0) {
        buttons &= 0x4000;
    }
    if (arg2 != -1 && D_800E0392[arg2] == 1) {
        sp78 = (buttons >> 15) & 1;
        sp80 = 0x2000;
    } else {
        sp78 = (buttons >> 13) & 1;
        sp80 = 0x8000;
    }
    sp70 = ((u16)buttons >> 14) & 1;
    sp60 = ((u16)buttons >> 7) & 1;
    sp68 = ((u16)buttons >> 5) & 1;
    if ((p->f354 & 4) || p->f43E >= 1000) {
        sp78 = 0;
        sp70 = 0;
    }
    if ((p->f354 & 8) || p->f43E >= 1000) {
        sp68 = 0;
        sp60 = 0;
    }
    p->f178 = 0x40;
    p->f17A = D_800D9130[p->f4B1].f6 * 75 / 100;
    p->f17C = D_800D9130[p->f4B1].f8 * 96 / 100;
    p->f17E = D_800D9130[p->f4B1].fA * 36 / 100;
    p->f180 = (D_800D9130[p->f4B1].fC << 7) / 100;
    if (gMode == 1 && p->f4BE >= 2 && gLevelSections[7] != 0 && p->f4C7 == 0) {
        t = *gLevelSections[7] >> 4;
        i = gRacers[gRankOrder].f388 - p->f388;
        if (t < i) {
            i = t;
        } else if (i < 0) {
            i = 0;
        }
        i = i * 180 / t;
        c3 = p->f4C3;
        if (c3 < i) {
            c3 += gTicks;
            if (i < c3) {
                c3 = i;
            }
        } else if (i < c3) {
            c3 -= gTicks;
            if (c3 < i) {
                c3 = i;
            }
        }
        p->f4C3 = c3;
        if (gSplitScreen == 0 && D_800B0BD2 == 0 && (p->f496 & 1) && !(p->f496 & 0x20) && D_800B0E38 < 7 && gCourse != 0x1F) {
            p->f4C3 = p->f4C3 * D_800E039A / 16;
        }
    } else {
        p->f4C3 = 0;
    }
    for (i = 0; i < 2; i++) {
        if (p->f4D4[i] != -1 && p->f4D4[i] < 0x40) {
            x = p->f4D4[i];
            t = x & 7;
            x += gTicks;
            p->f4D4[i] = x;
            if (x >= 0x40) {
                p->f4D0[i][0] = p->f4D0[i][1];
                p->f4D4[i] = 0x40;
            } else if ((x & 7) < t) {
                p->f4D0[i][0] = p->f4D0[i][1];
            again:
                t = D_800AC178[*gRandomBytes++ >> 3];
                if (t == p->f4D0[i][0]) goto again;
                p->f4D0[i][1] = t;
            }
        }
    }
    if (p->f4D6 == 0) {
        if ((p->f4E6 == -1 || p->f4B3 != 0) && p->f4F1 == -1 && p->f43E < 1000) {
            if (buttons & 0x800) {
                if (p->f48A == 0 && p->f4CE == 0 && !(p->f496 & 1)) {
                    D_800B0EC4 = 3;
                }
                p->f4CE = 1;
                if (p->f48A == 0x1A4 && p->f498 != -1 && gMode == 1) {
                    p->f4D6 = (gModeFlags & 2) ? 2 : 1;
                    p->f4DD |= 2;
                    p->f404 = p->x;
                    p->f408 = p->y;
                    p->f40C = p->z;
                    if (p->f4D6 == 1) {
                        WalkPathForward(p->f498, p->f49A, 2);
                    } else {
                        WalkPathBack(p->f498, p->f49A, 2);
                    }
                    p->f49C = D_800B0B20;
                    p->f49E = D_800B0F3C;
                    p->f3E8 = gPathNodes[gPathSegments[p->f49C].a + p->f49E].x << 5;
                    p->f3EC = gPathNodes[gPathSegments[p->f49C].a + p->f49E].y << 5;
                    p->f3F0 = gPathNodes[gPathSegments[p->f49C].a + p->f49E].z << 5;
                    InitAiModes(p, 1);
                    goto skip_fire;
                }
            } else {
                p->f4CE = 0;
            }
            if (buttons & 0x400) {
                PlayWheelSound(p, 0);
            } else {
                p->f4CC = 0;
            }
            if (buttons & 0x100) {
                PlayWheelSound(p, 1);
            } else {
                p->f4CD = 0;
            }
            if (buttons & 0x200) {
                if (p->f48A == 0x1A4 && D_800AC231[p->f4B2].a != -1 && D_800B07F4 == -1 && D_800B07E6 == 0 && gMode != 0xE && (gMode != 3 || gSplitScreen != 0)) {
                    UseItem(p);
                    p->f48A = 0;
                    InitAiModes(p, 1);
                } else if (p->f4CF == 0 && !(p->f496 & 1)) {
                    D_800B0EC4 = 4;
                }
                p->f4CF = 1;
            } else {
                p->f4CF = 0;
            }
            if (D_800B0EC4 != 0) {
                PlaySoundAt(9, PITCH(p), 0x60, p->x, p->y, p->z, -1);
            }
        }
    }
skip_fire:
    top = p->f178;
    t0 = p->f17A;
    p->f2E8 = p->x;
    p->f2EC = p->y;
    p->f2F0 = p->z;
    p->f44A = p->vy;
    sp38 = p->f390;
    sp40 = p->f394;
    top = top + (0x50 - top) * p->f4C3 / 180;
    mid = p->f17C;
    if (p->f4D6 == 0) {
        sv[0] = p->f4C8;
        if (p->f354 & 0x400) {
            p->f4C8 = 2;
        }
        if (p->f4C8 == 0) {
            s6 = top << 5;
            sp28 = mid;
            sp50 = 0xE00;
        } else if (p->f4C8 == 1) {
            if (p->f4E0 != 0 || (p->f174 & 2)) {
                s6 = (top << 6) / 3;
                sp28 = mid * 3 / 4;
                sp50 = 0x955;
            } else {
                sp50 = 0x4AA;
                s6 = (top << 5) / 3;
                sp28 = mid * 2 / 3;
            }
        } else {
            sp50 = 0x4AA;
            s6 = (top << 5) / 3;
            sp28 = mid * 2 / 3;
            t0 = t0 / 4;
        }
        s5 = t0;
        sp30 = s5 / 2;
        sp58 = p->f17E;
        p->f4C8 = sv[0];
        s7 = sp58 * 8;
        if (p->f4E0 != 0 && p->f4C8 == 0) {
            s6 = s6 * D_800ACCF0[p->f4F3].a / 128;
            sp28 = sp28 * D_800ACCF0[p->f4F3].b / 128;
            sp30 = sp30 * D_800ACCF0[p->f4F3].c / 128;
            s5 = s5 * D_800ACCF0[p->f4F3].d / 128;
        }
        if (p->f4E0 == 0) {
            s5 /= 2;
            sp30 /= 2;
            sp28 /= 2;
        }
        if (p->f4E0 != 0 && (p->f354 & 0x1000)) {
            s5 /= 2;
            sp30 /= 2;
        }
        if ((buttons & sp80) && (p->f4F1 == 2 || (p->f354 & 8) || p->f43E >= 1000)) {
            buttons -= sp80;
        }
        if (p->f4E0 != 0 && (p->f4F1 == 0x13 || p->f4F1 == 0x14)) {
            if (*gRandomBytes++ < 0x20) {
                buttons |= sp80;
            }
        }
        if (buttons & sp80) {
            if (p->f4E2 != 1 && p->f4E2 < 4) {
                if ((p->f4E0 != 0 && p->f4BA == 0) || p->f4E8 != -1 || ((p->f174 & 2) && p->f4C8 == 1)) {
                    p->f4E2 = 1;
                    p->f4E0 = 0;
                    if (p->f4E8 != -1) {
                        p->f4E9 = 1;
                        D_800D15C7[p->f4E8][0] = -1;
                        p->f4E8 = -1;
                    } else {
                        p->vy = -((p->f442 / 2 + 0x800) * 0x700) / 4096;
                    }
                    PlaySoundAt(0x21, PITCH(p), 0x80, p->x, p->y, p->z, -1);
                } else if (p->f4E2 == 2) {
                    p->f4E2 = 3;
                }
            } else if (p->f4E0 != 0) {
                p->f4E2 = 5;
            } else if (p->f4E2 == 6) {
                p->f4E2 = 3;
            }
        } else {
            if (p->f4E0 != 0) {
                p->f4E2 = 0;
            }
            if (p->f4E2 == 1) {
                p->f4E2 = 2;
            }
            if (p->f4E2 == 5) {
                p->f4E2 = 6;
            }
        }
        if (p->f4E0 != 0 && p->f4E9 != 0) {
            p->f4E9 = 0;
        }
        fp = 0;
        if (p->f4E7 != -1 || (p->f4E6 != -1 && p->f4B5 < 0xF0)) {
            sp60 = 0;
            sp68 = 0;
        }
        if (p->f390 < 0) {
            int sw = sp60;
            sp60 = sp68;
            sp68 = sw;
        }
        if (p->f484 != 0) {
            p->f484 -= gTicks;
            if (p->f484 < 0) {
                p->f484 = 0;
            }
        }
        i = gTicks;
        do {
            if (p->f484 == 0) {
                p->f482 += -p->f482 / 4;
                if (abs(p->f482) < 4) {
                    p->f482 = 0;
                }
            }
            p->ang += p->f482;
            fp += p->f482;
        } while (--i > 0);
        p->f4B9 = 0;
        if (sp70 != 0 && sp78 != 0) {
            if (p->f4E0 != 0 && p->f390 > 0) {
                t = p->f390 >> 6;
                if (t > 16) {
                    t = 16;
                }
                hd = p->f472 * t * gTicks / 64;
                fp += hd;
                p->ang += hd;
                s5 = s5 * ((t << 1) + t) / 32;
                p->f4B9 = 1;
            }
            sp78 = 0;
        }
        if (p->f4E0 != 0) {
            hd = p->f474 * gTicks;
            fp += hd;
            p->ang += hd;
        }
        sv[0] = 0;
        if (sp60 && !sp68) {
            u = sp58;
            if (p->f390 >= 0) {
                u = -u;
            }
        } else if (sp68 && !sp60) {
            if (p->f390 >= 0) {
                u = sp58;
            } else {
                u = -sp58;
            }
        } else {
            sv[0] = 1;
        }
        i = gTicks;
        do {
            if (sv[0] != 0) {
                if (p->f472 > 0) {
                    p->f472 -= sp58;
                    if (p->f472 < 0) {
                        p->f472 = 0;
                    }
                } else if (p->f472 < 0) {
                    p->f472 += sp58;
                    if (p->f472 > 0) {
                        p->f472 = 0;
                    }
                }
            } else {
                p->f472 += u;
                if (p->f472 > s7) {
                    p->f472 = s7;
                } else if (p->f472 < -s7) {
                    p->f472 = -s7;
                }
            }
            hd = p->f472 / 8;
            if (p->f482 == 0) {
                fp += hd;
                p->ang += hd;
            }
            if (p->f354 & 0x40110) {
                if (p->f354 & 0x110) {
                    lat = D_800C4F68[p->f4F2].x;
                    lon = D_800C4F68[p->f4F2].z;
                } else {
                    lat = p->f300;
                    lon = p->f308;
                }
                acc = ratan2((lat - p->x) >> 5, (lon - p->z) >> 5) & 0xFFF;
                ang = p->ang;
                t = acc - ang;
                if (t > 0x800) {
                    t -= 0x1000;
                } else if (t < -0x800) {
                    t += 0x1000;
                }
                if (p->f354 & 0x100) {
                    acc = (t < 0 ? acc + 0x400 : acc - 0x400) & 0xFFF;
                    t = acc - ang;
                    if (t > 0x800) {
                        t -= 0x1000;
                    } else if (t < -0x800) {
                        t += 0x1000;
                    }
                }
                hd = t / 32;
                fp += hd;
                p->ang += hd;
            }
        } while (--i > 0);
        if (p->f354 & 0x40) {
            if (p->f468 < 32) {
                i = p->f468;
            } else {
                i = 300 - p->f468;
                if (i > 32) {
                    i = 32;
                }
            }
            p->f304 = i * p->f300 / 32;
            p->ang += p->f304 * gTicks;
        }
        p->ang &= 0xFFF;
    }
    if (!(p->f354 & 1)) {
        if (p->f390 >= 0) {
            t = p->f472;
        } else {
            t = -p->f472;
        }
        if (p->f47C < t) {
            p->f47C += sp58 * gTicks;
            if (t < p->f47C) {
                p->f47C = t;
            }
        } else if (t < p->f47C) {
            p->f47C -= sp58 * gTicks;
            if (p->f47C < t) {
                p->f47C = t;
            }
        }
    }
    if (p->f4D6 != 0) {
        p->f4C4 = 1;
        p->f486 -= gTicks * 4;
        if (p->f486 < 0) {
            p->f486 = 0;
        }
        t = -p->ang & 0xFFF;
        {
            int c = gCosTable[t] >> 2;
            int s = gSinTable[t] >> 2;
            p->f390 = (p->vx * c + p->vz * s) / 4096;
            p->f394 = (-(p->vx * s) + p->vz * c) / 4096;
        }
    } else {
        if ((sp70 != 0 && sp78 == 0) || p->f4C4 != 0) {
            p->f4AA += gTicks;
            p->f4AB = 0;
            p->f4AF = 0;
            p->f480 += p->f4C4 ? gTicks * 8 : gTicks * 4;
            if (p->f480 > 0x100) {
                p->f480 = 0x100;
            }
        } else if (sp78 != 0 && sp70 == 0) {
            p->f4AA = 0;
            p->f4AB += gTicks;
            p->f4AF += gTicks;
            p->f480 -= gTicks * 4;
            if (p->f480 < -0x80) {
                p->f480 = -0x80;
            }
        } else {
            p->f4AA = 0;
            p->f4AB += gTicks;
            p->f4AF = 0;
            if (p->f480 > 0) {
                p->f480 -= gTicks * 6;
                if (p->f480 < 0) {
                    p->f480 = 0;
                }
            } else if (p->f480 < 0) {
                p->f480 += gTicks * 3;
                if (p->f480 > 0) {
                    p->f480 = 0;
                }
            }
        }
        if (p->f4AA > 0x80) {
            p->f4AA = 0x80;
        }
        if (p->f4AB > 0x80) {
            p->f4AB = 0x80;
        }
        if (p->f4AF > 0x80) {
            p->f4AF = 0x80;
        }
        if (gCountdown == 0 && (p->f173 & 0x50) && p->f4AB != 0 && p->f4AB < 8 && *gRandomBytes++ < 0x10) {
            PlaySoundAt(8, p->f4C8 ? 0xCC0 : 0x1100, 0x80, p->x, p->y, p->z, -1);
            p->f4ED = 1;
        } else {
            p->f4ED = 0;
        }
        if (p->f4F6 != 0) {
            p->x += (gSinTable[p->f476] / 32) * gTicks;
            p->z += (gCosTable[p->f476] / 32) * gTicks;
        }
        t = 0;
        if (gCountdown == 0) {
            t = p->f446 != 0;
        }
        if (t || (p->f48A != 0 && (buttons & 0x800) && p->f4F1 == -1 && (p->f4E6 == -1 || p->f4B3 != 0))) {
            p->f4C4 = 1;
            p->f350 += 0xFA;
            p->f4FA += gTicks * 3;
            if (p->f4FA > 0x40) {
                p->f4FA = 0x40;
            }
            if (t) {
                p->f446 -= gTicks;
                if (p->f446 < 0) {
                    p->f446 = 0;
                }
            } else {
                p->f48A -= gTicks;
                if (p->f48A < 0) {
                    p->f48A = 0;
                }
            }
            SetRacerRumble(p, 150);
            acc = 0x80;
            s6 = 0xE00;
            sp50 = 0xE00;
            s5 = 0x4B;
        } else {
            p->f4FA -= gTicks * 2;
            if (p->f4FA < 0) {
                p->f4FA = 0;
            }
            p->f4C4 = 0;
            if (sp70 != 0 && sp78 == 0) {
                acc = (gCountdown == 0) ? sp28 : 0;
            } else if (sp78 != 0 && sp70 == 0) {
                acc = -(sp28 * 3) / 4;
            } else {
                acc = 0;
            }
        }
        t = -p->ang & 0xFFF;
        cosv = gCosTable[t] >> 2;
        sinv = gSinTable[t] >> 2;
        lon = p->vz;
        lat = (p->vx * cosv + lon * sinv) / 4096;
        lon = (-(p->vx * sinv) + lon * cosv) / 4096;
        sp48 = lat;
        dlat = (p->f45E * cosv + p->f462 * sinv) / 4096;
        dlon = (-(p->f45E * sinv) + p->f462 * cosv) / 4096;
        sx = 0;
        sz = 0;
        i = gTicks;
        ex = 0;
        ez = 0;
        neg = -s6;
        half = neg / 2;
        do {
            lat += dlat;
            lat += ex;
            if (lat < 0) {
                lat += s5;
                if (lat > 0) {
                    lat = 0;
                }
            } else if (lat > 0) {
                lat -= s5;
                if (lat < 0) {
                    lat = 0;
                }
            }
            if (lat > s6) {
                lat += (s6 - lat) / 8;
            } else if (lat < neg) {
                lat += (neg - lat) / 8;
            }
            sx += lat;
            lon += dlon;
            lon += ez;
            if (acc == 0) {
                if (lon < 0) {
                    lon += sp30;
                    if (lon > 0) {
                        lon = 0;
                    }
                } else if (lon > 0) {
                    lon -= sp30;
                    if (lon < 0) {
                        lon = 0;
                    }
                }
            } else {
                lon += acc;
            }
            if (lon < half) {
                lon += (half - lon) / 8;
            } else {
                if (lon > sp50) {
                    lon += (sp50 - lon) / 4;
                }
                if (p->f4C4 == 0 && lon > s6) {
                    lon += (s6 - lon) / 8;
                }
            }
            sz += lon;
        } while (--i > 0);
        p->f45E = 0;
        p->f462 = 0;
        p->f390 = lon;
        p->f394 = lat;
        {
            int c = gCosTable[p->ang] >> 2;
            int s = gSinTable[p->ang] >> 2;
            p->vx = (lat * c + lon * s) / 4096;
            p->vz = (-(lat * s) + lon * c) / 4096;
            lat = (sx * c + sz * s) / 4096;
            lon = (-(sx * s) + sz * c) / 4096;
        }
        p->x += lat;
        p->z += lon;
        if (p->f354 & 0x20) {
            i = gTicks;
            do {
                u = p->f300 - p->x;
                acc = p->f308 - p->z;
                p->vx += u / 64;
                p->vz += acc / 64;
                p->x += p->vx;
                p->z += p->vz;
            } while (--i > 0);
        }
        sv[0] = p->f4C8;
        sv[1] = p->f398;
        if (p->f354 & 0x400) {
            hd = 0x3000;
            if (p->f4F1 == 1) {
                hd = 0x2000;
            }
            acc = p->f320 + (p->f184 << 5) - hd + gSinTable[(((gFrameCount & 0x1F) << 7) + (p->f4D7 << 9)) & 0xFFF] / 8;
            if (acc - p->f338 < 0x4000) {
                p->f4C8 = 2;
                p->f398 = acc;
            }
        }
        neg = 0;
        if (p->f354 & 1) {
            p->f486 = 0;
            p->f4C9 = 0;
        } else {
            t = 4;
            if (gCountdown == 0) {
                if (p->f4C8 != 2) {
                    neg = D_800ACCF0[p->f4F3].c >> 3;
                }
                if (neg < p->f4AA && (p->f4C8 == 2 || p->f390 < s6 / 4)) {
                    p->f486 += t * gTicks;
                    if (p->f486 > 0x100) {
                        p->f486 = 0x100;
                    }
                } else {
                    p->f486 -= t * gTicks;
                    if (p->f486 < 0) {
                        p->f486 = 0;
                    }
                }
            }
            if (p->f390 > 0 && p->f4AF != 0) {
                p->f4C9 = 1;
            } else {
                p->f4C9 = 0;
            }
        }
        if (p->f4E8 == -1 && p->f4E7 == -1 && (p->f4E6 == -1 || p->f4B3 != 0)) {
            if (p->f4C8 == 2 || (p->f4C8 == 1 && (p->f174 & 2))) {
                if ((p->f174 & 2) && p->f4F1 == -1) {
                    h = p->f398 + 0x201;
                } else {
                    h = p->f398 - (p->f184 << 5) + 1;
                }
                i = gTicks;
                do {
                    t = 0x50;
                    if ((p->f174 & 2) && p->f4F1 == -1) {
                        t = 0x14;
                    }
                    p->y += (h - p->y) / t;
                    if (p->vy > 0) {
                        if (p->f4E0 != 0) {
                            p->vy -= 0x60;
                        } else {
                            p->vy -= 0x30;
                        }
                        if (p->vy < 0) {
                            p->vy = 0;
                        }
                    } else if (p->vy < 0) {
                        p->vy += 0x30;
                        if (p->vy > 0) {
                            p->vy = 0;
                        }
                    }
                    p->y += p->vy;
                } while (--i > 0);
                p->f460 = 0;
            } else {
                i = gTicks;
                do {
                    p->vy += 0x60 + p->f460;
                    if (p->vy > 0x1800) {
                        p->vy = 0x1800;
                    } else if (p->vy < -0xC00) {
                        if (p->vy < -0x1800) {
                            p->vy = -0x1800;
                        }
                        p->vy += (-0xC00 - p->vy) / 8;
                    }
                    p->y += p->vy;
                } while (--i > 0);
                p->f460 = 0;
            }
            p->f4C8 = sv[0];
            p->f398 = sv[1];
        }
    }
    if (p->f4D7 < gNumCameras) {
        i = -1;
        if (p->f440 > 800) {
            i = 0xD;
        }
        if (i != -1) {
            PlaySoundAt(i, *gRandomBytes++ * 2 + 5000, 0x60, p->x, p->y, p->z, p->f4D7 + 6);
        }
    }
    if (p->f4D6 != 0) {
        UpdateRacerGround(p);
    } else {
        UpdateLaunchPad(p);
        t = p->f4E7;
        if (t == -1) {
            UpdateWarp(p);
            if (p->f4E6 == t || p->f4B3 != 0) {
                SnapRacerToPad(p);
                if (p->f4E8 == t) {
                    UpdateSpinningRings(p);
                }
                UpdateRacerGround(p);
                if (p->f4E8 == t) {
                    UpdateJumpRamps(p);
                }
                if ((p->f496 & 0x40) && p->f4EE != t) {
                    HoldRacerAtPoint(p);
                }
            }
        }
        FindTrackEdge(p);
    }
    for (i = 0; i < p->f170; i++) {
        if (p->f354 & 0x01000001) {
            p->w[i].f4 = 0;
            continue;
        }
        u = 0;
        if (p->w[i].fA & 0x38) {
            u = -(abs(p->f480 / 2) + 0x40);
        } else if (p->f4D6 == 0 && !(p->w[i].fA & 0xC0)) {
            if (p->f4E0 == 0 && p->f4C8 == 2 && !(p->w[i].fA & 1)) {
                u = p->f390 * 11 / (p->w[i].f6 * 2);
            } else if (p->f4E0 != 0 || (p->w[i].fA & 1)) {
                u = p->f390 * 11 / p->w[i].f6;
                if (p->w[i].fA & 1) {
                    u += p->f486;
                }
            } else {
                u = p->w[i].f4;
                if (u > 0) {
                    u -= gTicks * 12;
                    if (u < 0) {
                        u = 0;
                    }
                } else if (u < 0) {
                    u += gTicks * 12;
                    if (u > 0) {
                        u = 0;
                    }
                }
            }
            if (p->f390 > 0 && p->f4AF != 0) {
                u = 0;
            }
        }
        c3 = gTicks;
        do {
            p->w[i].f4 += (u - p->w[i].f4) / 4;
            if (abs(u - p->w[i].f4) < 4) {
                p->w[i].f4 = u;
            }
            p->w[i].f2 += p->w[i].f4;
        } while (--c3 > 0);
        p->w[i].f2 &= 0xFFF;
    }
    c = 0;
    if (p->f4E0 != 0) {
        c = abs(p->f394) > abs(p->f390);
    }
    t = p->f400 >> 5;
    p->f4E1 = c;
    if (t > 64) {
        t = 64;
    }
    if (p->f4D7 < gNumCameras && p->f4E0 != 0 && p->f171 != 0 && p->f4C8 == 0 && (c != 0 || p->f486 != 0 || p->f4C9 != 0)) {
        SetRacerRumble(p, 0x4B);
        switch (p->f4F3) {
        case 0:
        case 6:
        case 9:
        case 12:
        case 13:
        case 14:
            i = 0x1C;
            break;
        default:
            i = 0x1A;
            break;
        }
        if (i != -1) {
            PlaySoundAt(i, 5000, t, p->x, p->y, p->z, p->f4D7 + 4);
        }
    }
    if (gMode != 0x12) {
        if (p->f4C7 != 0) {
            p->f38C += gTicks;
        } else {
            UpdateRaceProgress(p);
        }
        if (gEvent == 3) {
            UpdateRacerSegment(p);
        }
        if (gCourse != 0x1E) {
            t = -1;
            if (p->f4C7 == 0) {
                if (((gMode == 2 || gMode == 3) && p->f358 > 0x2BF1F)
                    || (gMode == 7 && p->f358 > 0x15F8F)
                    || (gMode == 0x14 && gRaceTime > 0x2BF1F)
                    || (gMode == 1 && gRaceTime > 0x2BF1F && p->f4BF < gNumLaps)
                    || (D_800B07E6 != 0 && gRaceTime >= D_800ACF30[gEvent])) {
                    t = 2;
                }
            }
            if (t != -1) {
                p->f4C7 = t;
                p->f4F9 = -0x80;
                p->f496 |= 1;
                p->f4DD |= ((s8)*gRandomBytes++ < 0) ? 0x20 : 0x10;
                InitAiModes(p, 1);
            }
        }
        if (p->f47A != 0) {
            p->f47A -= gTicks;
            if (p->f47A <= 0) {
                p->f47A = 0;
                InitAiModes(p, 1);
            }
        }
    }
    {
        int b, c;
        t = (p->f394 - sp40) * 2;
        b = sp48 / 2;
        c = t - b;
        p->f3C4 += c;
        p->f3C8 += b - t;
        p->f3CC += c;
        t = (sp38 - p->f390) * 2;
        p->f3AC += t;
        p->f3B0 += t;
        p->f3B4 += t / 2; /* must be `/ 2`: `>> 1` gives the same code but a frame 8 bytes smaller */
    }
    if (!(p->f354 & 1)) {
        if (p->f354 & 0x80) {
            acc = 0;
        } else {
            acc = ratan2((p->f2C0 >> 5) - (p->f324 >> 10), (p->f2C8 >> 5) - (p->f32C >> 10)) & 0xFFF;
            t = acc - p->ang;
            if (t > 0x800) {
                t -= 0x1000;
            } else if (t < -0x800) {
                t += 0x1000;
            }
            acc = t << 6;
        }
        t = 0x40 - (p->f400 >> 5);
        if (t < 0) {
            t = 0;
        }
        StepSprings(&p->f3A0, acc, t, p->f4F1);
        c3 = gTicks;
        do {
            t = p->f348;
            p->f34C += p->f350;
            if (t < 0) {
                p->f34C += 0x80;
            } else if (t > 0) {
                p->f34C -= 0x80;
            }
            p->f348 += p->f34C;
            if (t < 0 && p->f348 > 0) {
                p->f34C = p->f34C * 3 / 4;
            } else if (t > 0 && p->f348 < 0) {
                p->f34C = p->f34C * 3 / 4;
            }
            if (p->f348 < -0x6000) {
                p->f348 = -0x6000;
            } else if (p->f348 > 0x6000) {
                p->f348 = 0x6000;
            }
            if (abs(p->f348) == 0x6000) {
                p->f34C = 0;
            }
        } while (--c3 > 0);
    }
    p->f350 = 0;
    if (p->f4FC != -1) {
        p->f4B0 += gTicks;
        if (p->f4B0 > 60) {
            p->f4FC = -1;
        }
    }
    if (p->f354 & 1) {
        t = p->f400 >> 5;
        if (t > 64) {
            t = 64;
        }
        i = gTicks;
        do {
            p->ang += p->f448 * t / 64;
        } while (--i > 0);
        p->ang &= 0xFFF;
    } else {
        p->f448 = fp / gTicks;
    }
    if (p->f4A6 < p->f4A7) {
        p->f4A6 += gTicks;
        if (p->f4A6 > p->f4A7) {
            p->f4A6 = p->f4A7;
        }
    }
    if (p->f4A6 == p->f4A7) {
        p->cur[0][0] = p->tgt[0][0];
        p->src[0][0] = p->tgt[0][0];
        p->cur[1][0] = p->tgt[1][0];
        p->src[1][0] = p->tgt[1][0];
        p->cur[2][0] = p->tgt[2][0];
        p->src[2][0] = p->tgt[2][0];
        p->cur[0][1] = p->tgt[0][1];
        p->src[0][1] = p->tgt[0][1];
        p->cur[1][1] = p->tgt[1][1];
        p->src[1][1] = p->tgt[1][1];
        p->cur[2][1] = p->tgt[2][1];
        p->src[2][1] = p->tgt[2][1];
    } else {
        p->cur[0][0] = p->src[0][0] + (p->tgt[0][0] - p->src[0][0]) * p->f4A6 / p->f4A7;
        p->cur[1][0] = p->src[1][0] + (p->tgt[1][0] - p->src[1][0]) * p->f4A6 / p->f4A7;
        p->cur[2][0] = p->src[2][0] + (p->tgt[2][0] - p->src[2][0]) * p->f4A6 / p->f4A7;
        p->cur[0][1] = p->src[0][1] + (p->tgt[0][1] - p->src[0][1]) * p->f4A6 / p->f4A7;
        p->cur[1][1] = p->src[1][1] + (p->tgt[1][1] - p->src[1][1]) * p->f4A6 / p->f4A7;
        p->cur[2][1] = p->src[2][1] + (p->tgt[2][1] - p->src[2][1]) * p->f4A6 / p->f4A7;
    }
    t = (p->f48A < 0x1A4) ? 0x60 : 0;
    if (t < p->f47E) {
        p->f47E -= gTicks * 4;
        if (p->f47E < t) {
            p->f47E = t;
        }
    } else if (p->f47E < t) {
        p->f47E += gTicks * 4;
        if (t < p->f47E) {
            p->f47E = t;
        }
    }
    if (p->f354 & 0x2000) {
        p->f45E += -p->vx / 16;
        p->f462 += -p->vz / 16;
    }
    if (p->f4F7 != 0 && p->f4F6 == 0) {
        p->vx = (p->x - p->f2E8) / gTicks;
        p->vz = (p->z - p->f2F0) / gTicks;
    }
    if (p->f354 & 0x8000) {
        t = gSinTable[(p->f468 * 0x60) & 0xFE0] / 32;
        p->f3C8 += t;
        p->f3CC += t;
    } else if (p->f354 & 0x80) {
        p->f3B4 += 0x200;
    } else if (p->f4F1 == 0x16) {
        t = gSinTable[(p->f468 << 6) & 0xFC0] / 64;
        p->f3C8 += t;
        p->f3CC += t;
    } else if (p->f4F1 == 0x15) {
        p->f3B4 -= 0x200;
    }
    {
        short *pa, *pb;
        int ta, tb;
        ta = p->f3A4 / 64;
        tb = p->f3BC / 64;
        pa = &p->f454;
        pb = &p->f456;
        j = gTicks;
        sk = 4;
        do {
            *pa += ((short)ta - *pa) / sk;
            *pb += ((short)tb - *pb) / sk;
        } while (--j > 0);
    }
    if (p->f44C != 0) {
        p->f44C -= gTicks;
        if (p->f44C <= 0) {
            p->f4F0 = (p->f4F0 + 1) & 1;
            p->f44C = ((*gRandomBytes++ >> 6) + 4) * 60;
        }
    }
    {
        short *pa, *pb, *pc;
        int ta, tb, tc;
        ta = p->f3A8 / 64;
        tb = p->f3D8 / 64;
        tc = p->f3C0 / 64;
        pa = &p->f458;
        pb = &p->f45A;
        pc = &p->f45C;
        j = gTicks;
        sk = 4;
        do {
            *pa += ((short)ta - *pa) / sk;
            *pb += ((short)tb - *pb) / sk;
            *pc += ((short)tc - *pc) / sk;
        } while (--j > 0);
    }
    if (p->f503 != 0) {
        p->f503 -= gTicks;
        if (p->f503 < 0) {
            p->f503 = 0;
        }
    }
    if (gMode == 1 && p->f4D7 < gNumCameras && !(p->f4F9 & 0x7F)) {
        if (!(gModeFlags & 2)) {
            if (abs(p->f48C) < 0x600) {
                return;
            }
        } else if (abs(p->f48C) >= 0x200) {
            return;
        }
        if (p->f503 == 0) {
            p->f503 = 30;
        }
    }
}
