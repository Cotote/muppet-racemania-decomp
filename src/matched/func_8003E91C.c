#include "names.h"
/* UpdateRacerGround - per-frame track/ground update for one racer (Player *p).
 * When not airborne-locked (unk4D6 == 0), checks a respawn/fall condition via CheckWallHit and, if hit,
 * plays effects/sounds, spawns particles and restores the saved position.  Then finds the track segment
 * under the racer (gCeilingFace / gGroundFace, clamping p->y to the floor heights), eases the ground normal
 * p->n[] towards the segment's, sets surface type (unk4F3) and per-surface params, ground contact/landing
 * flags (unk4C8, unk4DB, unk4E0), builds the orientation matrix (MakeMatrixYZX) and the four corner points
 * (SetRacerDecal), updates the vertical velocity / suspension values, and finally steers the yaw/pitch
 * angles (unkC/unk10) towards gAimYaw/gAimPitch computed from the up vector.
 * The listed size also covers a tiny unreferenced helper that follows it (RotatePointX).
 * Matches byte-for-byte with: GCC 2.7.2 -O2 -G8, maspsx 2.56, GNU as -G0
 *   verify.py: EXACT UpdateRacerGround: all 5884 bytes identical at 0x8003E91C
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct { short m[3][3]; int t[3]; } MATRIX;
typedef struct { int vx, vy, vz, pad; } VECTOR;
typedef struct { short x, y, z; } SV3;

typedef struct {
    u16 v[4];
    short n[3];
    union { u16 flags; struct { u8 lo, hi; } b; } u;
} Seg;

typedef struct {
    int x;                    /* 0x000 */
    int y;
    int z;
    u16 unkC;                 /* 0x00C */
    short unkE;
    u16 unk10;
    u8 pad012[0x164 - 0x012];
    short unk164;             /* 0x164 */
    short unk166;
    short unk168;
    short unk16A;
    u8 pad16C[0x174 - 0x16C];
    u8 unk174;                /* 0x174 */
    u8 unk175;
    short unk176;
    u8 pad178[0x184 - 0x178];
    short unk184;             /* 0x184 */
    u8 pad186[0x2D0 - 0x186];
    short n[3];               /* 0x2D0 */
    short n2[3];              /* 0x2D6 */
    u8 pad2DC[4];
    Seg *seg;                 /* 0x2E0 */
    void *unk2E4;
    int ox;                   /* 0x2E8 */
    int oy;
    int oz;
    int vx;                   /* 0x2F4 */
    int vy;
    int vz;
    u8 pad300[0x31C - 0x300];
    int unk31C;               /* 0x31C */
    int unk320;
    u8 pad324[0x338 - 0x324];
    int unk338;               /* 0x338 */
    u8 pad33C[0x348 - 0x33C];
    int unk348;               /* 0x348 */
    int unk34C;
    int unk350;
    int unk354;
    u8 pad358[0x398 - 0x358];
    int unk398;               /* 0x398 */
    u8 pad39C[0x400 - 0x39C];
    int unk400;               /* 0x400 */
    u8 pad404[0x438 - 0x404];
    short unk438;             /* 0x438 */
    short unk43A;
    u8 pad43C[0x44A - 0x43C];
    short unk44A;             /* 0x44A */
    u8 pad44C[0x45E - 0x44C];
    u16 unk45E;               /* 0x45E */
    u16 pad460;
    u16 unk462;
    short unk464;
    short unk466;
    u8 pad468[0x476 - 0x468];
    short unk476;             /* 0x476 */
    u8 pad478[0x4BA - 0x478];
    u8 unk4BA;                /* 0x4BA */
    u8 unk4BB;
    u8 unk4BC;
    u8 unk4BD;
    u8 pad4BE[0x4C5 - 0x4BE];
    u8 unk4C5;                /* 0x4C5 */
    u8 pad4C6[2];
    u8 unk4C8;                /* 0x4C8 */
    u8 pad4C9[0x4D6 - 0x4C9];
    s8 unk4D6;                /* 0x4D6 */
    s8 unk4D7;
    u8 pad4D8;
    s8 unk4D9;
    u8 pad4DA;
    s8 unk4DB;
    u8 pad4DC;
    s8 unk4DD;
    u8 pad4DE[2];
    s8 unk4E0;                /* 0x4E0 */
    u8 pad4E1[2];
    s8 unk4E3;
    u8 pad4E4;
    s8 unk4E5;
    u8 pad4E6[2];
    s8 unk4E8;                /* 0x4E8 */
    s8 unk4E9;
    u8 pad4EA[0x4F1 - 0x4EA];
    s8 unk4F1;                /* 0x4F1 */
    u8 pad4F2;
    s8 unk4F3;
    u8 pad4F4[2];
    s8 unk4F6;
    s8 unk4F7;
    u8 pad4F8[0x502 - 0x4F8];
    s8 unk502;                /* 0x502 */
    u8 pad503;
} Player;

typedef struct { u8 a; u8 pad[7]; } Tab8;
typedef struct { s8 a; u8 pad[0x2B]; } Ent2C;

extern short gSinTable[];
extern Tab8 D_800ACCF5[];
extern Tab8 D_800ACCF6[];
extern Tab8 D_800ACCF7[];
extern short *gCosTable;
extern int gRaceTime;
extern int gTicks;
extern u8 *gRandomBytes;
extern int gCountdown;
extern u16 D_800B0CA2;
extern u16 D_800B0CA4;
extern short gNumCameras;
extern SV3 D_800B0EA8;
extern Ent2C D_800D15C7[];

int D_800B0A54;
short gAimYaw;
short gAimPitch;
short D_800B0AC8;
Seg *gCeilingFace;
short D_800B0AE4;
int gCeilingY;
Seg *gGroundFace;
int gGroundY;
int D_800B0BFC;
int D_800B0C0C;
short D_800B0C30;
short D_800B0C40;
int D_800B0C84;
int D_800B0C9C;
u16 D_800B0CA0;
int D_800B0CF0;
int D_800B0CFC;
short D_800B0DA4;
short D_800B0F62;
short D_800B0F68;
Seg *D_800B0F8C;
u8 *D_800B0F90;

extern void SpawnStreak(int, int, int, int, int, int, int, int, int, int, int);
extern void UpdateRacerTilt(Player *);
extern short CheckWallHit(int, int, int, int, int, int);
extern void QueryGround(int, int, int);
extern void SetRacerDecal(VECTOR *, VECTOR *, VECTOR *, VECTOR *, VECTOR *, Player *);
extern void MakeMatrixYZX(short, short, short, MATRIX *);
extern void SetRacerRumble(Player *, int);
extern void EaseRacerTilt(Player *);
extern void PlaySoundAt(int, int, int, int, int, int, int);
extern int ratan2(int, int);

int abs(int);

#define LOAD(X, Y, Z) y_ = (Y); z_ = (Z); x_ = (X);
#define LOOK \
    y_ = -y_; \
    gAimYaw = -ratan2(z_, y_) & 0xFFF; \
    c_ = gCosTable[gAimYaw] >> 2; \
    s_ = gSinTable[gAimYaw] >> 2; \
    t_ = (y_ * c_ - z_ * s_) / 4096; \
    z_ = (y_ * s_ + z_ * c_) / 4096; \
    y_ = t_; \
    gAimPitch = ratan2(x_, y_) & 0xFFF;

void UpdateRacerGround(Player *p) {
    VECTOR base;
    SV3 dir;
    SV3 up;
    VECTOR corner[4];
    int pt[3][4];
    short off[2][4];
    MATRIX m;

    u8 s4;
    u8 s5;
    int oldy;
    int t;
    int e;
    Seg *seg;
    short i;
    short n;
    int x_, y_, z_, c_, s_, t_;
    VECTOR *a;
    VECTOR *b;

    s4 = p->unk4E0;
    s5 = p->unk4BA;
    p->unk4D9 = 0;
    if (p->unk4D6 == 0) {
        D_800B0F68 = p->unkE;
        D_800B0F62 = p->unk438;
        D_800B0DA4 = p->unk43A;
        D_800B0C30 = p->unk175;
        D_800B0CF0 = p->vx;
        D_800B0CFC = p->vz;
        if (CheckWallHit(p->ox, p->oy, p->oz, p->x, p->y, p->z) != 0) {
            t = D_800B0C40 >> 4;
            if (t > 0xFF) t = 0xFF;
            if (D_800B0C40 > 0x800) {
                if (*gRandomBytes++ < 0x20) {
                    p->unk4DD |= ((s8)*gRandomBytes++ < 0) ? 0x20 : 0x10;
                }
            }
            SetRacerRumble(p, t);
            if (t > 0x80) t = 0x80;
            PlaySoundAt(0x1D, 0x1600, t, p->x, p->y, p->z, -1);
            t = (p->unkE - D_800B0AC8 + 0x400) & 0xFFF;
            if (p->unk4D7 < gNumCameras) {
                pt[0][0] = p->x + ((p->unk176 * gSinTable[t]) >> 9);
                pt[1][0] = p->unk338;
                pt[2][0] = p->z + ((p->unk176 * gCosTable[t]) >> 9);
                i = 0;
                do {
                    SpawnStreak(pt[0][0], pt[1][0], pt[2][0], (s8)*gRandomBytes++ * 2, (s8)*gRandomBytes++ * 2,
                                  (s8)*gRandomBytes++ * 2, 0x18, 0x10, 0xFF, 0x7F, 0);
                    i++;
                } while (i < 3);
            }
            if (p->unk4E8 != -1) {
                p->unk4E9 = 1;
                D_800D15C7[p->unk4E8].a = -1;
                p->unk4E8 = -1;
            }
            p->x = D_800B0BFC;
            p->z = D_800B0C0C;
            p->vx = D_800B0CF0;
            p->vz = D_800B0CFC;
            p->unk4D9 = 1;
        }
    }
    oldy = p->y;
    QueryGround(p->x, ((oldy + p->unk438) + (oldy + p->unk43A)) / 2, p->z);
    if (gGroundFace == 0) {
        p->unk502 = 0;
        p->vx = 0;
        p->vy = 0;
        p->vz = 0;
        p->x = p->ox;
        p->y = p->oy;
        p->z = p->oz;
        return;
    }
    p->unk4BA = 0;
    seg = 0;
    if (D_800B0C84 != 0 && D_800B0C9C < p->y + p->unk43A) {
        t = 1;
        if (p->y + p->unk438 < D_800B0C9C) {
            p->y = D_800B0C9C - p->unk438;
            p->unk4BA = 1;
        }
        p->unk31C = gCeilingY;
        seg = gCeilingFace;
    } else {
        t = 0;
    }
    if (t == 0 || p->y + p->unk438 < gGroundY) {
        if (p->y + p->unk43A >= gGroundY) {
            p->y = gGroundY - p->unk43A;
        }
        p->unk31C = gGroundY;
        seg = gGroundFace;
    }
    if (p->y + p->unk43A >= p->unk31C) {
        p->y = p->unk31C - p->unk43A;
    }
    p->seg = seg;
    p->unk2E4 = D_800B0F8C;
    if (p->unk4D6 != 0) {
        p->y = oldy;
    }
    if (gCountdown != 0 || gRaceTime < 300) {
        p->n[0] = seg->n[0];
        p->n[1] = seg->n[1];
        p->n[2] = seg->n[2];
    } else {
        t = (p->unk400 * gTicks) / 2;
        if (seg->n[0] < p->n[0]) {
            p->n[0] -= t;
            if (p->n[0] < seg->n[0]) p->n[0] = seg->n[0];
        } else if (seg->n[0] > p->n[0]) {
            p->n[0] += t;
            if (p->n[0] > seg->n[0]) p->n[0] = seg->n[0];
        }
        if (seg->n[1] < p->n[1]) {
            p->n[1] -= t;
            if (p->n[1] < seg->n[1]) p->n[1] = seg->n[1];
        } else if (seg->n[1] > p->n[1]) {
            p->n[1] += t;
            if (p->n[1] > seg->n[1]) p->n[1] = seg->n[1];
        }
        if (seg->n[2] < p->n[2]) {
            p->n[2] -= t;
            if (p->n[2] < seg->n[2]) p->n[2] = seg->n[2];
        } else if (seg->n[2] > p->n[2]) {
            p->n[2] += t;
            if (p->n[2] > seg->n[2]) p->n[2] = seg->n[2];
        }
    }
    dir.x = p->n[0];
    dir.y = p->n[1];
    dir.z = p->n[2];
    p->unk4F3 = seg->u.b.hi;
    if ((p->unk354 & 0x1000) && p->unk4F1 != 0x17 && p->unk4F3 != 0xC) {
        p->unk4F3 = 2;
    }
    if (D_800B0F8C != 0) {
        up.x = D_800B0CA0;
        up.y = D_800B0CA2;
        up.z = D_800B0CA4;
    } else {
        up.x = 0;
        up.y = -0x1000;
        up.z = 0;
    }
    p->unk398 = D_800B0A54;
    if (p->unk31C - (p->y + p->unk43A) < 0x200) {
        p->unk4E0 += gTicks;
        if (p->unk4E0 > 0x40) p->unk4E0 = 0x40;
    } else {
        p->unk4E0 = 0;
    }
    p->unk4F7 = p->unk4F6;
    if (p->unk4E0 != 0 && (seg->u.flags & 0xFF80) == 0xC80) {
        p->unk4F6 = 1;
        a = (VECTOR *)(D_800B0F90 + seg->v[0]);
        b = (VECTOR *)(D_800B0F90 + seg->v[1]);
        pt[0][0] = (a->vx + b->vx) / 2;
        pt[2][0] = (a->vz + b->vz) / 2;
        a = (VECTOR *)(D_800B0F90 + seg->v[2]);
        b = (VECTOR *)(D_800B0F90 + seg->v[3]);
        pt[0][1] = (a->vx + b->vx) / 2;
        pt[2][1] = (a->vz + b->vz) / 2;
        p->unk476 = ratan2(pt[0][0] - pt[0][1], pt[2][0] - pt[2][1]) & 0xFFF;
    } else {
        p->unk4F6 = 0;
    }
    n = p->unk4C8;
    t = abs(p->unk184) * 32;
    if (D_800B0A54 < p->y - t) {
        p->unk4C8 = 2;
    } else if (D_800B0A54 < p->y) {
        p->unk4C8 = 1;
    } else {
        p->unk4C8 = 0;
    }
    if (p->unk354 & 0x200000) {
        p->unk4C8 = 0;
    }
    if (p->unk4C8 != 0) {
        if (D_800B0C84 != 0 && p->y > D_800B0C9C && D_800B0A54 < D_800B0C9C) {
            p->unk4C8 = 0;
        }
    }
    if (p->unk4C8 != 0 && n == 0) {
        p->unk4DB = 1;
    } else {
        p->unk4DB = 0;
    }
    p->unk4C5 = p->unk398 < p->unk31C;
    if ((p->unk4E3 != -1 && p->unk4E0 == 0) || p->unk4D6 != 0 || p->unk4E8 != -1 || (p->unk354 & 0x10000000)) {
        dir = D_800B0EA8;
    } else if ((p->unk174 & 2) && p->unk4C8 == 1 && p->unk4E0 == 0) {
        if (D_800B0F8C != 0) {
            dir.x = D_800B0F8C->n[0];
            dir.y = D_800B0F8C->n[1];
            dir.z = D_800B0F8C->n[2];
        } else {
            dir.x = 0;
            dir.y = -0x1000;
            dir.z = 0;
        }
    } else if (p->unk4C8 != 0) {
        if (p->unk4E0 == 0) {
            dir = up;
        }
    }
    if (p->unk4C8 != 0) {
        if (p->unk4DB != 0) {
            i = 0x20;
        } else {
            i = -1;
            if (*gRandomBytes++ < 0x10) i = 0x1F;
        }
        if (i != -1) {
            PlaySoundAt(i, 0x1600, 0x60, p->x, p->y, p->z, -1);
        }
    }
    if (p->unk398 < p->unk31C && (D_800B0C84 == 0 || p->y <= D_800B0C9C || p->unk398 >= D_800B0C9C)) {
        p->unk320 = p->unk398;
    } else {
        p->unk320 = p->unk31C;
    }
    {
        int y_ = p->n[1], z_ = p->n[2], x_ = p->n[0];
        int c_, s_, t_;
        p->unk4BB = D_800ACCF5[p->unk4F3].a;
        p->unk4BC = D_800ACCF6[p->unk4F3].a;
        p->unk4BD = D_800ACCF7[p->unk4F3].a;
        LOOK;
    }
    MakeMatrixYZX(gAimYaw, p->unkE, gAimPitch, &m);
    base.vx = p->x;
    base.vy = p->unk31C;
    base.vz = p->z;
    pt[0][0] = 0x1000;
    pt[2][0] = 0x1000;
    off[0][0] = off[0][3] = (p->unk164 << 12) / 4096;
    off[0][1] = off[0][2] = (p->unk166 << 12) / 4096;
    off[1][0] = off[1][1] = (p->unk168 << 12) / 4096;
    off[1][2] = off[1][3] = (p->unk16A << 12) / 4096;
    i = 0;
    do {
        pt[0][i] = p->x + ((off[0][i] * m.m[0][0] + off[1][i] * m.m[0][2]) >> 7);
        pt[1][i] = p->unk31C + ((off[0][i] * m.m[1][0] + off[1][i] * m.m[1][2]) >> 7);
        pt[2][i] = p->z + ((off[0][i] * m.m[2][0] + off[1][i] * m.m[2][2]) >> 7);
        corner[i].vx = pt[0][i];
        corner[i].vy = pt[1][i];
        corner[i].vz = pt[2][i];
        i++;
    } while (i < 4);
    if (!(p->unk354 & 0x08000000)) {
        SetRacerDecal(&base, &corner[0], &corner[1], &corner[2], &corner[3], p);
    }
    if (p->unk4D6 != 0) {
        p->unk466 = 0;
        p->unk502 = D_800B0AE4;
        i = gTicks;
        p->n2[0] = dir.x;
        p->n2[1] = dir.y;
        p->n2[2] = dir.z;
        p->unk348 = 0;
        p->unk34C = 0;
        do {
            p->unk464 += (p->unk466 - p->unk464) / 8;
        } while (--i > 0);
    } else if (p->unk4E8 == -1) {
        e = p->unk4E0;
        if (!(p->unk354 & 1)) {
            if (p->unk4F1 == 2) {
                p->unk466 = -0xC00;
            } else if (e == 0 || s4 != 0) {
                if (p->unk466 > 0) {
                    p->unk466 -= gTicks << 9;
                    if (p->unk466 < 0) p->unk466 = 0;
                } else if (p->unk466 < 0) {
                    p->unk466 += gTicks << 9;
                    if (p->unk466 > 0) p->unk466 = 0;
                }
            } else {
                p->unk466 = 0;
            }
            i = gTicks;
            do {
                p->unk464 += (p->unk466 - p->unk464) / 8;
            } while (--i > 0);
        }
        if (p->unk4BA != 0) {
            if (s5 == 0 && p->y > p->oy) {
                p->vy = 0;
            }
            if (p->unk4BA != 0) {
                p->vy = (p->y - p->oy) / gTicks;
            }
        }
        if (p->unk4E0 != 0 && s4 == 0) {
            t = abs(p->vy >> 5);
            if (t > 0xFF) t = 0xFF;
            SetRacerRumble(p, t);
            if (t > 0x80) t = 0x80;
            PlaySoundAt(0xA, 0x1600, t, p->x, p->y, p->z, -1);
            if (p->unk4F3 == 0xD) {
                PlaySoundAt(0x12, 0x1600, t, p->x, p->y, p->z, -1);
            }
        }
        if ((p->unk354 & 0x400) || p->unk4C8 == 2) goto apply;
        if (p->unk4E0 != 0) {
            if (s4 == 0 && p->y < p->oy) {
                p->vy = 0;
            } else if (p->unk4C8 != 2) {
                p->vy = (p->y - p->oy) / gTicks;
            }
        apply:
          if (gCountdown == 0 && !(p->unk354 & 0x100000)) {
            t = 0x60;
            if (p->unk4C8 == 2 && p->unk4E0 == 0) t = 0x30;
            pt[0][0] = (dir.x * t) / 4096;
            pt[2][0] = (dir.z * t) / 4096;
            if (p->unk4F6 != 0) {
                pt[0][0] /= 4;
                pt[2][0] /= 4;
            }
            p->unk45E += pt[0][0];
            p->unk462 += pt[2][0];
          }
        } else if (s4 != 0) {
            p->vy = (p->y - p->oy) / gTicks;
        }
        if (p->unk502 == 0 && D_800B0AE4 != 0 && p->vy < 0) {
            p->vy = 0;
        }
        p->unk502 = D_800B0AE4;
    }
    if (p->unk4E0 != 0 || p->unk4C8 != 0 || p->unk4E3 != -1 || p->unk4E8 != -1 || p->unk4D6 != 0 || (p->unk354 & 0x400)) {
        LOAD(dir.x, dir.y, dir.z); LOOK;
        p->n2[0] = dir.x;
        p->n2[1] = dir.y;
        p->n2[2] = dir.z;
    } else {
        LOAD(p->n2[0], p->n2[1], p->n2[2]); LOOK;
    }
    t = 8;
    if (p->unk4E0 != 0 && p->unk4E0 < 0x10) t = 4;
    n = gTicks;
    do {
        i = gAimYaw - p->unkC;
        if (i > 0x800) i -= 0x1000;
        else if (i < -0x800) i += 0x1000;
        p->unkC = (p->unkC + i / t) & 0xFFF;
        i = gAimPitch - p->unk10;
        if (i > 0x800) i -= 0x1000;
        else if (i < -0x800) i += 0x1000;
        p->unk10 = (p->unk10 + i / t) & 0xFFF;
    } while (--n > 0);
    UpdateRacerTilt(p);
    if (p->unk4D6 == 0 && p->unk4E8 == -1) {
        p->unk34C += (p->unk44A - p->vy) * 4;
        if (p->unk174 & 2) {
            p->unk350 += (s8)*gRandomBytes++ * 2;
        }
    }
    p->unk4E5 = 0;
    EaseRacerTilt(p);
}

void RotatePointX(int x, int y, int a, int *out) {
    int t;
    a = -a & 0xFFF;
    t = x * gSinTable[a];
    *out = (y * gCosTable[a] - t) / 16384;
}
