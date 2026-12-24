#include "names.h"
/* UpdateProjectiles - per-frame update of the 4 thrown projectiles in gProjectiles[] (0x48-byte Obj).
 * For each active one: expires it after its lifetime (burst effect + sound), ages a cooldown, spins it,
 * then runs gTicks physics sub-steps (optional homing along the gPathSegments/gPathNodes path via
 * SquareRoot0 distance, track-normal push, drag, velocity clamps, gravity, hover at floor-0x2000),
 * checks wall collision with CheckWallHit (bounce + sparks, or explode), finds the ground under it
 * (D_800B0C84 / gGroundFace segments: floor/ceiling clamps, bounce off the surface normal via
 * ReflectVector, sparks), may hit a target found by HitBase (sets a random hit flag on the
 * owner's unk4DD), tests every racer in gRacers[] for a hit (knock-back, score/time bonuses for the
 * owner in some modes, effects), and finally draws its shadow (AddShadowQuad) and a random trail puff.
 * Matches byte-for-byte with: GCC 2.7.2 -O2 -G8, maspsx 2.56, GNU as -G0
 *   verify.py: EXACT UpdateProjectiles: all 7040 bytes identical at 0x80069648
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct {
    u16 v[4];
    short n[3];
    union { u16 flags; struct { u8 lo, hi; } b; } u;
} Seg;

typedef struct {
    int x;                    /* 0x00 */
    int y;
    int z;
    int vx;                   /* 0x0C */
    int vy;
    int vz;
    int floor;                /* 0x18 */
    int tx;                   /* 0x1C */
    int tz;
    int px;                   /* 0x24 */
    int pz;
    u8 player;                /* 0x2C */
    u8 pad2D;
    u8 active;                /* 0x2E */
    u8 hitB;                  /* 0x2F */
    u8 hitA;                  /* 0x30 */
    u8 pad31;
    s8 dir;                   /* 0x32 */
    u8 onGround;              /* 0x33 */
    u16 flags;                /* 0x34 */
    short timer;              /* 0x36 */
    short life;               /* 0x38 */
    u16 angle;                /* 0x3A */
    short spin;               /* 0x3C */
    short segA;               /* 0x3E */
    short segB;               /* 0x40 */
    short cool;               /* 0x42 */
    Seg *seg;                 /* 0x44 */
} Obj;

typedef struct {
    u8 pad000[0x2F4];
    int vx;                   /* 0x2F4 */
    int vy;
    int vz;
    u8 pad300[0x330 - 0x300];
    int unk330;               /* 0x330 */
    u8 pad334[4];
    int unk338;               /* 0x338 */
    u8 pad33C[4];
    int unk340;               /* 0x340 */
    u8 pad344[0x43C - 0x344];
    u16 unk43C;               /* 0x43C */
    u16 unk43E;
    u16 unk440;               /* 0x440 */
    u8 pad442[2];
    short unk444;             /* 0x444 */
    u8 pad446[0x492 - 0x446];
    u16 unk492;               /* 0x492 */
    u16 unk494;
    u8 pad496[0x4AC - 0x496];
    u8 unk4AC;                /* 0x4AC */
    u8 pad4AD[3];
    s8 unk4B0;                /* 0x4B0 */
    u8 pad4B1[2];
    u8 unk4B3;
    u8 pad4B4[0x4C7 - 0x4B4];
    u8 unk4C7;                /* 0x4C7 */
    u8 pad4C8[0x4D6 - 0x4C8];
    s8 unk4D6;                /* 0x4D6 */
    s8 unk4D7;
    u8 pad4D8[0x4DD - 0x4D8];
    s8 unk4DD;                /* 0x4DD */
    u8 pad4DE[0x4E6 - 0x4DE];
    s8 unk4E6;                /* 0x4E6 */
    s8 unk4E7;
    u8 pad4E8[0x4FB - 0x4E8];
    u8 unk4FB;                /* 0x4FB */
    s8 unk4FC;
    u8 pad4FD[0x504 - 0x4FD];
} Player;

typedef struct { short a; u8 pad[0x22]; } Path;
typedef struct { int x; int y; int z; int w; } Node;
typedef struct { int x; int z; } P2;

extern short gModeFlags;
extern Node *gPathNodes;
extern Seg *gCeilingFace;
extern int gTicks;
extern int gCeilingY;
extern Seg *gGroundFace;
extern short D_800B0B20;
extern int gGroundY;
extern u8 *gRandomBytes;
extern int D_800B0BFC;
extern int D_800B0C0C;
extern short D_800B0C30;
extern Path *gPathSegments;
extern Seg *D_800B0C84;
extern short gNumExtraRacers;
extern int D_800B0C9C;
extern int D_800B0CF0;
extern int D_800B0CFC;
extern short gMode;
extern short D_800B0DA4;
extern int D_800B0DAC;
extern short gNumRacers;
extern P2 *D_800B0ED0;
extern P2 *D_800B0ED8;
extern int D_800B0EDC;
extern int D_800B0EE0;
extern int D_800B0EE4;
extern short D_800B0F3C;
extern short D_800B0F62;
extern short D_800B0F68;
extern Player gRacers[];
extern Obj gProjectiles[];

extern void SpawnStreak(int, int, int, int, int, int, int, int, int, int, int);
extern short FindFaceOwner(Seg *);
extern short FindEdgeOwner(int);
extern int CheckWallHit(int, int, int, int, int, int);
extern void QueryGround(int, int, int);
extern void ReflectVector(int, int, int, int, int, int);
extern void SetRacerRumble(Player *, int);
extern short HitBase(Obj *, int);
extern void PlaySoundAt(int, int, int, int, int, int, int);
extern void GetSteerSteps(Player *, int);
extern void AddShadowQuad(int, int, int, Seg *, int, int, int, int);
extern void SpawnParticle(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
extern void WalkPathForward(int, int, int);
extern void WalkPathBack(int, int, int);
extern int SquareRoot0(int);

#define HITRAND                                              \
    {                                                        \
        d = *gRandomBytes++;                                   \
        if (d < 0x55) gRacers[o->player].unk4DD |= 8;     \
        else if (d < 0xAA) gRacers[o->player].unk4DD |= 4; \
        else gRacers[o->player].unk4DD |= 2;              \
        goto done;                                           \
    }

void UpdateProjectiles(void) {
    int unused[4]; /* never used, but its 16-byte stack slot is in the original frame */
    Obj *o;
    Player *p;
    Path *e;
    int ox, oy, oz;
    short j;
    short s;
    u8 hitB;
    u8 hitA;
    short i;
    int dx, dz, d; /* d is also the HITRAND temp: sharing it makes it a global pseudo (v1) */
    int d2;        /* separate, block-local divisor for the respawn spray (gets v0) */
    int bx, bz;
    int t;
    int lo, hi;
    short old;
    short sz;

    o = gProjectiles;
    for (i = 0; i < 4; i++, o++) {
        if (o->active == 0) continue;
        o->timer += gTicks;
        if (o->life < o->timer) {
            SetRacerRumble(&gRacers[o->player], 0x4B);
            SpawnParticle(o->x, o->y, o->z, 0, 0, 0, 0, *gRandomBytes++ * 16, o->spin, 0x11, 0x80, 0x80, 0x80, 0x180, 0x180, 0x20);
            PlaySoundAt(0x14, 0x1600, 0x80, o->x, o->y, o->z, -1);
            o->active = 0;
            continue;
        }
        o->angle = (o->angle + o->spin * gTicks) & 0xFFF;
        hitB = o->hitB;
        hitA = o->hitA;
        if ((o->cool -= gTicks) < 0) o->cool = 0;
        if ((o->flags & 0x40) && o->onGround) {
            if (*gRandomBytes++ < 0x20) {
                o->vy = -0x540;
                PlaySoundAt(0x15, 0x1600, 0x80, o->x, o->y, o->z, -1);
            }
        }
        if ((o->flags & 0x400) && o->cool == 0) {
            if (*gRandomBytes++ < 0x20) {
                PlaySoundAt(0xB, 0x1600, 0xA0, o->x, o->y, o->z, -1);
                o->cool = (*gRandomBytes++ >> 2) + 0x1E;
            }
        }
        ox = o->x;
        oy = o->y;
        oz = o->z;
        j = gTicks;
        do {
            if ((o->flags & 0x100) && o->segA != -1 && gMode == 1) {
                dx = (o->tx - o->px) >> 5;
                dz = (o->tz - o->pz) >> 5;
                if (SquareRoot0(dx * dx + dz * dz) < 0xA0) {
                    if (o->dir > 0) {
                        WalkPathForward(o->segA, o->segB, 1);
                    } else {
                        WalkPathBack(o->segA, o->segB, 1);
                    }
                    e = (Path *)(D_800B0B20 * sizeof(Path) + (int)gPathSegments); /* index + base order matters */
                    o->tx = gPathNodes[e->a + D_800B0F3C].x << 5;
                    o->tz = gPathNodes[e->a + D_800B0F3C].z << 5;
                    o->segA = D_800B0B20;
                    o->segB = D_800B0F3C;
                }
                dx = (o->tx - o->px) >> 4;
                dz = (o->tz - o->pz) >> 4;
                d = SquareRoot0(dx * dx + dz * dz) + 1;
                dx = (dx << 12) / d;
                dz = (dz << 12) / d;
                o->px += (dx * 0xA0) >> 7;
                o->pz += (dz * 0xA0) >> 7;
                o->vx += (o->px - o->x) / 64;
                o->vz += (o->pz - o->z) / 64;
            }
            if (o->flags & 0x20) {
                if (o->onGround) {
                    o->vx += o->seg->n[0] / 32;
                    o->vz += o->seg->n[2] / 32;
                }
                o->vx = o->vx * 127 / 128;
                o->vz = o->vz * 127 / 128;
            }
            if (o->vx > 0x1000) o->vx += (0x1000 - o->vx) / 4;
            else if (o->vx < -0x1000) o->vx += (-0x1000 - o->vx) / 4;
            if (o->vy > 0x1800) o->vy += (0x1800 - o->vy) / 4;
            else if (o->vy < -0x1800) o->vy += (-0x1800 - o->vy) / 4;
            if (o->vz > 0x1000) o->vz += (0x1000 - o->vz) / 4;
            else if (o->vz < -0x1000) o->vz += (-0x1000 - o->vz) / 4;
            if (o->flags & 0x10) o->vy += 0x60;
            if (o->flags & 0x80) {
                int t;
                t = o->floor - 0x2000;
                o->vy += (t - o->y) / 128;
                if (o->y < t) {
                    if (o->y + o->vy >= t) o->vy = o->vy * 3 / 4;
                } else if (t < o->y) {
                    if (t >= o->y + o->vy) o->vy = o->vy * 3 / 4;
                }
            }
            j--;
            o->x += o->vx;
            o->y += o->vy;
            o->z += o->vz;
        } while (j > 0);
        D_800B0F68 = 0;
        if (o->flags & 0x40) {
            D_800B0F62 = -0x2000;
            D_800B0DA4 = 0;
            D_800B0C30 = 8;
        } else if (o->flags & 0x600) {
            D_800B0F62 = -0x2000;
            D_800B0DA4 = 0x2000;
            D_800B0C30 = 8;
        } else {
            D_800B0F62 = -0x1000;
            D_800B0DA4 = 0x1000;
            D_800B0C30 = 0x10;
        }
        D_800B0CF0 = o->vx;
        D_800B0CFC = o->vz;
        if (CheckWallHit(ox, oy, oz, o->x, o->y, o->z) != 0) {
            s = FindEdgeOwner(D_800B0DAC);
            if (s != -1 && HitBase(o, s) == 1) HITRAND
            if (o->flags & 8) {
                o->x = D_800B0BFC;
                o->z = D_800B0C0C;
                o->vx = D_800B0CF0;
                o->vz = D_800B0CFC;
                bz = D_800B0ED0->z - D_800B0ED8->z;
                bx = D_800B0ED8->x - D_800B0ED0->x;
                d2 = SquareRoot0(bz * bz + bx * bx) + 1;
                bz = (bz << 8) / d2;
                bx = (bx << 8) / d2;
                j = 3;
                do {
                    SpawnStreak(o->x, o->y, o->z, bz + (s8)*gRandomBytes++ * 2, (s8)*gRandomBytes++ * 2,
                                  bx + (s8)*gRandomBytes++ * 2, 0x18, 0x10, 0xFF, 0x7F, 0);
                } while (--j > 0);
                if (o->flags & 1) o->spin = (s8)*gRandomBytes++;
                if (!(o->flags & 0x40)) PlaySoundAt(0x21, 0x1600, 0x80, o->x, o->y, o->z, -1);
            } else {
                o->active = 0;
                SetRacerRumble(&gRacers[o->player], 0x4B);
                SpawnParticle(o->x, o->y, o->z, 0, 0, 0, 0, *gRandomBytes++ * 16, o->spin, 0x11, 0x80, 0x80, 0x80, 0x180, 0x180, 0x20);
                PlaySoundAt(0x14, 0x1600, 0x80, o->x, o->y, o->z, -1);
            }
        }
        QueryGround(o->x, o->y, o->z);
        lo = o->y + D_800B0F62;
        hi = o->y + D_800B0DA4;
        o->hitB = 0;
        o->hitA = 0;
        if (gGroundFace != 0) {
            t = 0;
            if (D_800B0C84 != 0 && D_800B0C9C < hi) {
                t = 1;
                if (lo < D_800B0C9C) {
                    o->y = D_800B0C9C - D_800B0F62;
                    if (hitA == 0) {
                        s = FindFaceOwner(D_800B0C84);
                        if (s != -1 && HitBase(o, s) == 1) HITRAND
                        ReflectVector(o->vx, o->vy, o->vz, D_800B0C84->n[0], D_800B0C84->n[1], D_800B0C84->n[2]);
                        if (o->flags & 4) {
                            j = 3;
                            o->vx = D_800B0EDC;
                            o->vy = D_800B0EE0;
                            o->vz = D_800B0EE4;
                            o->hitA = 1;
                            do {
                                SpawnStreak(o->x, o->y, o->z, (s8)*gRandomBytes++ * 2, (s8)*gRandomBytes++ * 2 + 0x100,
                                              (s8)*gRandomBytes++ * 2, 0x18, 0x10, 0xFF, 0x7F, 0);
                            } while (--j > 0);
                            o->spin = (s8)*gRandomBytes++;
                        } else {
                            o->hitA = 1;
                        }
                        if (!(o->flags & 0x40)) PlaySoundAt(0x21, 0x1600, 0x80, o->x, o->y, o->z, -1);
                    }
                    if (!(o->flags & 4)) o->vy = (o->y - oy) / gTicks;
                }
                o->floor = gCeilingY;
                o->seg = gCeilingFace;
            }
            if (t == 0 || lo < gGroundY) {
                if (gGroundY < hi) {
                    o->onGround = 1;
                    o->y = gGroundY - D_800B0DA4;
                    if (hitB == 0) {
                        s = FindFaceOwner(gGroundFace);
                        if (s != -1 && HitBase(o, s) == 1) HITRAND
                        if (o->flags & 4) {
                            ReflectVector(o->vx, o->vy, o->vz, gGroundFace->n[0], gGroundFace->n[1], gGroundFace->n[2]);
                            j = 3;
                            o->vx = D_800B0EDC;
                            o->vy = D_800B0EE0;
                            o->vz = D_800B0EE4;
                            o->hitB = 1;
                            do {
                                SpawnStreak(o->x, o->y, o->z, (s8)*gRandomBytes++ * 2, (s8)*gRandomBytes++ * 2 - 0x100,
                                              (s8)*gRandomBytes++ * 2, 0x18, 0x10, 0xFF, 0x7F, 0);
                            } while (--j > 0);
                            o->spin = (s8)*gRandomBytes++;
                        } else {
                            o->hitB = 1;
                        }
                        if (!(o->flags & 0x40)) PlaySoundAt(0x21, 0x1600, 0x80, o->x, o->y, o->z, -1);
                    }
                    if (!(o->flags & 4)) o->vy = (o->y - oy) / gTicks;
                } else {
                    o->onGround = 0;
                }
                o->floor = gGroundY;
                o->seg = gGroundFace;
            }
            if (o->floor < hi) o->y = o->floor - D_800B0DA4;
        }
        t = 0x8000;
        p = gRacers;
        for (j = 0; j < gNumRacers + gNumExtraRacers; j++, p++) {
            if (p->unk4D6 == 0 && (p->unk4E6 == -1 || p->unk4B3 != 0) && p->unk4E7 == -1 && j != o->player &&
                (u32)(o->x - p->unk330 + 0x4000) < t && (u32)(o->y - p->unk338 + 0x4000) < t &&
                (u32)(o->z - p->unk340 + 0x4000) < t) {
                o->active = 0;
                GetSteerSteps(p, 1);
                p->vx = p->vx / 2 + o->vx / 2;
                p->vy = p->vy / 2 - 0x4CC;
                p->vz = p->vz / 2 + o->vz / 2;
                if (p->unk4C7 == 0 && gRacers[o->player].unk4C7 == 0 &&
                    (p->unk4D7 < gNumRacers || gRacers[o->player].unk4D7 < gNumRacers)) {
                    if (gMode == 2 || gMode == 7 || (gModeFlags & 8)) {
                        old = p->unk440;
                        p->unk43E += 100;
                        p->unk440 += 100;
                        gRacers[o->player].unk43C += 100;
                        gRacers[o->player].unk4FC = 10;
                        gRacers[o->player].unk4B0 = 0;
                        gRacers[o->player].unk444 = 100;
                        p->unk4FC = 10;
                        p->unk4B0 = 0;
                        p->unk444 = -100;
                        if (old < 1000 && (short)p->unk440 >= 1000) {
                            gRacers[o->player].unk4FB++;
                            gRacers[o->player].unk4FC = 0x10;
                            gRacers[o->player].unk4B0 = 0;
                        }
                    }
                    if (gMode == 1) {
                        gRacers[o->player].unk492++;
                        p->unk494++;
                        if (gModeFlags == 0 || gModeFlags == 2 || gModeFlags == 0x10) {
                            gRacers[o->player].unk4FC = 0xF;
                            gRacers[o->player].unk4B0 = 0;
                            gRacers[o->player].unk444 = 1;
                            p->unk4FC = 0xF;
                            p->unk4B0 = 0;
                            p->unk444 = -1;
                        }
                    }
                    if (gMode == 0x14 && p->unk4AC != 0) {
                        p->unk4AC--;
                        p->unk4FC = 0xD;
                        p->unk4B0 = 0;
                        p->unk444 = -1;
                    }
                }
                gRacers[o->player].unk4DD |= ((s8)*gRandomBytes++ < 0) ? 4 : 2;
                p->unk4DD |= ((s8)*gRandomBytes++ < 0) ? 0x20 : 0x10;
                SetRacerRumble(p, 0xC8);
                SpawnParticle(o->x, o->y, o->z, p->vx, p->vy, p->vz, 0, *gRandomBytes++ * 16, o->spin, 0x11, 0x80, 0x80, 0x80, 0x180, 0x180, 0x20);
                PlaySoundAt(0x14, 0x1600, 0x80, o->x, o->y, o->z, -1);
                PlaySoundAt(0xA, 0x1600, 0x80, o->x, o->y, o->z, -1);
                break;
            }
        }
    done:
        if (o->active) {
            t = 7;
            if (o->flags & 0x600) t = 10;
            AddShadowQuad(o->x, o->floor, o->z, o->seg, t, 0x80, 0x80, 0);
            if (*gRandomBytes++ < 0x80) {
                sz = (*gRandomBytes++ >> 2) + 0x40;
                if (o->flags & 0x200) {
                    SpawnParticle(o->x + ((s8)*gRandomBytes++ << 5), o->y + ((s8)*gRandomBytes++ << 5),
                                  o->z + ((s8)*gRandomBytes++ << 5), o->vx / 8, o->vy / 8, o->vz / 8, 8, 0, 0, 0xF, 0,
                                  0x80, 0x80, sz, sz, 0x20);
                } else if (o->flags & 0x400) {
                    SpawnParticle(o->x + ((s8)*gRandomBytes++ << 5), o->y + ((s8)*gRandomBytes++ << 5),
                                  o->z + ((s8)*gRandomBytes++ << 5), o->vx / 8, o->vy / 8, o->vz / 8, 8,
                                  *gRandomBytes++ << 4, (s8)*gRandomBytes++ / 2, 9, 0x80, 0x80, 0x80, sz, sz, 0x20);
                }
            }
        }
    }
}
