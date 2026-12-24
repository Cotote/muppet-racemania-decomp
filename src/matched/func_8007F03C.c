#include "common.h"
/* SpawnRacerParticles - per-frame particle/effect spawner.
 * Part 1: for each of D_800B0C58 emitters (D_800D1C80->items[], flags in D_800D19C4[]) that is active
 * and not within +-10000 of any of the gNumCameras objects gCameras[], picks a random direction
 * (rand / DirFromAngles) and spawns a puff with SpawnParticle.
 * Part 2: for every racer gRacers[] (if gDrawFlags & 1) that is near an object: dust/spark/smoke
 * effects (SpawnStreak, SpawnParticle) depending on surface type (unk4F3), speed, wheel sub-objects
 * (sub[]/sub2[]), boost/damage flags, matrices m1/m2 (offset vector in gRotated[3]) and random
 * bytes from gRandomBytes.
 * Status: EXACT, plain C.
 * Notes: IsFarFromCameras (IsFarFromCameras) and RotateOffset (RotateOffset) are the real functions, inlined because the
 * original had them in the same source file.
 * RandomPart: a byte divided by a u8 *variable* that turns out to be a constant compiles to a plain shift, but leaves an unused
 * 8-byte stack slot. The original frame has two of those. Any two of the four divisions of this kind (/ 8, / 32, one of
 * the two / 4) give the same bytes, so which two the original wrote this way is a guess, and so is the helper's name.
 */
typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { int vx, vy, vz, pad; } VECTOR;
typedef struct { short m[3][3]; } SM;

typedef struct {
    int x;          /* 0x00 */
    int pad04;
    int y;          /* 0x08 */
    int pad0C;
    int z;          /* 0x10 */
    int pad14;
    short f18;      /* 0x18 */
    short pad1A;
    short f1C;      /* 0x1C */
    short pad1E[2];
    short f22;      /* 0x22 */
    short pad24;
    u16 flags;      /* 0x26 */
    u8 pad28[4];
} Sub;

typedef struct {
    int x, y, z;    /* 0x00 */
    u8 pad0C[6];
    s8 type;        /* 0x12 */
    u8 bits;        /* 0x13 */
    u8 pad14[4];
} Sub2;

typedef struct {
    int x;                    /* 0x000 */
    int y;
    int z;
    u8 pad00C[8];
    Sub sub[6];               /* 0x014 */
    Sub2 sub2[3];             /* 0x11C */
    short f164;               /* 0x164 */
    short f166;
    short f168;
    short f16A;
    short pad16C;
    short f16E;               /* 0x16E */
    u8 f170;                  /* 0x170 */
    u8 f171;
    u8 f172;
    u8 pad173;
    u8 f174;                  /* 0x174 */
    u8 pad175;
    short f176;               /* 0x176 */
    u8 pad178[8];
    short f180;               /* 0x180 */
    u8 pad182[0x18C - 0x182];
    MATRIX m1;                /* 0x18C */
    MATRIX m2;                /* 0x1AC */
    u8 pad1CC[0x20C - 0x1CC];
    SM sm[6];                 /* 0x20C */
    u8 pad278[0x2F4 - 0x278];
    int vx;                   /* 0x2F4 */
    int vy;
    int vz;
    u8 pad300[0x31C - 0x300];
    int f31C;                 /* 0x31C */
    u8 pad320[0x330 - 0x320];
    int f330;                 /* 0x330 */
    int pad334;
    int f338;                 /* 0x338 */
    int pad33C;
    int f340;                 /* 0x340 */
    int pad344;
    int f348;                 /* 0x348 */
    int pad34C[2];
    int f354;                 /* 0x354 */
    u8 pad358[0x390 - 0x358];
    int f390;                 /* 0x390 */
    int f394;
    int f398;
    u8 pad39C[0x400 - 0x39C];
    int f400;                 /* 0x400 */
    u8 pad404[0x440 - 0x404];
    short f440;               /* 0x440 */
    short f442;
    u8 pad444[0x486 - 0x444];
    short f486;               /* 0x486 */
    u8 pad488[0x4A4 - 0x488];
    u8 f4A4;                  /* 0x4A4 */
    u8 f4A5;
    u8 pad4A6[4];
    u8 f4AA;                  /* 0x4AA */
    u8 pad4AB[0x4B5 - 0x4AB];
    u8 f4B5;                  /* 0x4B5 */
    u8 f4B6;
    u8 pad4B7[4];
    u8 r;                     /* 0x4BB */
    u8 g;
    u8 b;
    u8 pad4BE[0x4C4 - 0x4BE];
    u8 f4C4;                  /* 0x4C4 */
    u8 f4C5;
    u8 pad4C6[2];
    u8 f4C8;                  /* 0x4C8 */
    u8 f4C9;
    u8 pad4CA[0x4D6 - 0x4CA];
    s8 f4D6;                  /* 0x4D6 */
    u8 pad4D7[0x4E0 - 0x4D7];
    s8 f4E0;                  /* 0x4E0 */
    s8 f4E1;
    u8 pad4E2[4];
    s8 f4E6;                  /* 0x4E6 */
    s8 f4E7;
    u8 pad4E8[5];
    s8 f4ED;                  /* 0x4ED */
    s8 f4EE;
    u8 pad4EF[4];
    s8 f4F3;                  /* 0x4F3 */
    u8 pad4F4[0x504 - 0x4F4];
} Car;

typedef struct {
    u8 pad00[0x34];
    int x, y, z;
    u8 pad40[0x70 - 0x40];
} Obj70;

typedef struct {
    int x, y, z;
    int x2, y2, z2;
    u8 pad18[0x3C - 0x18];
} Item;

typedef struct {
    int count;
    Item items[1];
} Mgr;

typedef struct {
    short size;
    short pad;
    s8 active;
    u8 pad5[7];
} Emit;

typedef struct { u8 r, g, b; } RGB3;
typedef struct { u8 r, g, b, pad; } RGB4;

extern RGB4 D_800AC198[];
extern RGB3 D_800AC1D8[];
extern RGB3 D_800ACD15;
extern u16 gModeFlags;
extern int gTicks;
extern short gEvent;
extern s8 *gRandomBytes;
extern s8 D_800B0C58;
extern short gNumExtraRacers;
extern u16 gDrawFlags;
extern short gNumRacers;
extern short gNumCameras;
extern Car gRacers[];
extern Obj70 gCameras[];
extern Emit D_800D19C4[];
extern Mgr *D_800D1C80;
extern VECTOR gRotated;

extern void SpawnStreak(int, int, int, int, int, int, int, int, int, int, int);
extern void DirFromAngles(int, int, SVECTOR *);
extern void GetModelPartPos(int, short);
extern void SpawnParticle(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
extern int rand();
int abs(int);
extern void MulMatrix0(MATRIX *, void *, MATRIX *);


extern inline int IsFarFromCameras(int x, int y, int z, int r) {
    short i;
    Obj70 *v = gCameras;
    unsigned int d = r * 2;

    for (i = 0; i < gNumCameras; i++, v++) {
        if ((unsigned int)(x - v->x + r) <= d && (unsigned int)(z - v->z + r) <= d &&
            (unsigned int)(y - v->y + r) <= d) {
            return 0;
        }
    }
    return 1;
}

static inline void RotateOffset(int x, int y, int z, MATRIX *m) {
    int nx = -x;
    int nz = -z;
    gRotated.vx = (nx * m->m[0][0] + y * m->m[0][1] + nz * m->m[0][2]) >> 7;
    gRotated.vy = (nx * m->m[1][0] + y * m->m[1][1] + nz * m->m[1][2]) >> 7;
    gRotated.vz = (nx * m->m[2][0] + y * m->m[2][1] + nz * m->m[2][2]) >> 7;
}

/* 0 .. 255 / n */
static inline u8 RandomPart(u8 n) {
    return (u8)*gRandomBytes++ / n;
}

void SpawnRacerParticles(void) {
    int i;
    Item *e;
    Car *car;
    int far1;
    int ra;
    short sz;
    int kind;
    u8 fl[8];
    SVECTOR sv;
    MATRIX mat;
    int sel;
    u8 r;
    u8 g;
    int ox;
    int oz;
    u8 bl;
    int px;
    int py;
    int pz;
    short size;
    Sub *sp;
    Sub2 *s2;
    short t;
    short t6;
    short t5;
    u8 done;

    if (D_800B0C58 != 0) {
        e = D_800D1C80->items;
        for (i = 0; i < D_800B0C58; i++, e++) {
            if (D_800D19C4[i].active == 1 && (u8)*gRandomBytes++ < 0x40) {
                far1 = IsFarFromCameras(e->x, e->y, e->z, 10000);
                if (!far1) {
                    sel = 0x8000 / (D_800D19C4[i].size / 2);
                    ra = rand() / 8;
                    DirFromAngles(ra, rand() / 8, &sv);
                    sz = D_800D19C4[i].size / 3 + *gRandomBytes++ / 4;
                    if (kind < 0x10) kind = 0x10;
                    SpawnParticle(e->x * 32 + (sv.vx << 8) / sel, e->y * 32 + (sv.vy << 8) / sel,
                                  e->z * 32 + (sv.vz << 8) / sel,
                                  (e->x2 - e->x) / 2, (e->y2 - e->y) / 2, (e->z2 - e->z) / 2,
                                  0, 0, *gRandomBytes++ / 4, 0x14, 0x80, 0x80, 0x80, sz, sz, 0x40);
                }
            }
        }
    }
    if (gDrawFlags & 1) {
        car = gRacers;
        for (i = 0; i < gNumRacers + gNumExtraRacers; i++, car++) {
            if (IsFarFromCameras(car->x >> 5, car->y >> 5, car->z >> 5, 10000)) continue;
            *(int *)&fl[0] = 0;
            *(int *)&fl[4] = 0;
            if (car->f4E1) fl[2] = 1;
            if (car->f486 > 0x40 && car->f170 && car->f4E0) fl[1] = 1;
            if ((car->f4F3 == 1 || car->f4F3 == 2) && abs(car->y - car->f31C) < 0x1000 &&
                (abs(car->f390) > 0x200 || abs(car->f394) > 0x200)) fl[0] = 1;
            if (car->f172) fl[3] = 1;
            if (car->f4D6) fl[5] = 1;
            if (car->f4C4) fl[6] = 1;
            done = 0;
            kind = car->f348 * (0x80 - car->f180) / 0x8000;
            if (car->f4E0 && !(car->f174 & 2) &&
                (kind >= car->f16E || (car->f171 == 0 && !(car->f354 & 0x200000)))) {
                SpawnStreak(car->x, car->y, car->z, *gRandomBytes++ * 2, *gRandomBytes++ * 2,
                              *gRandomBytes++ * 2, 0x18, 0x10, 0xFF, 0x7F, 0);
            }
            if (!(car->f354 & 0x1000)) {
                if (car->f4E0 && !done && car->f4F3 == 0xB &&
                    (car->f400 > 0x100 || (u8)*gRandomBytes++ < 0x40)) {
                    kind = (u8)*gRandomBytes++ / 86;
                    SpawnParticle(car->f330 + (*gRandomBytes++ << 5), car->f338,
                                  car->f340 + (*gRandomBytes++ << 5), *gRandomBytes++ * 4,
                                  -((u8)*gRandomBytes++ * 2) - 0x200, *gRandomBytes++ * 4, 0x30, 0, 0, 0x15,
                                  D_800AC1D8[kind].r, D_800AC1D8[kind].g, D_800AC1D8[kind].b, 0x60, 0x60, 0x20);
                } else if (car->f4D6 == 0 && car->f4E7 == -1 && !done && car->f171 != 0) {
                    if ((abs(car->f394) > abs(car->f390) || car->f4C9) && car->f4E0) {
                        sel = (u8)*gRandomBytes++ % car->f171;
                        sp = &car->sub[sel];
                        RotateOffset(sp->f18, 0, sp->f1C, &car->m1);
                        px = car->x + gRotated.vx;
                        py = car->y + gRotated.vy;
                        pz = car->z + gRotated.vz;
                        size = sp->f22 * car->f442 / 4096;
                        SpawnParticle(px, py, pz,
                                      *gRandomBytes++ / 2, 0, *gRandomBytes++ / 2, -0xC, 0, *gRandomBytes++ / 2, 2,
                                      car->r, car->g, car->b, size, size, 0x20);
                    } else if (car->f486 > 0x40 && car->f4E0) {
                        sel = (u8)*gRandomBytes++ % car->f171;
                        if (!(car->sub[sel].flags & 1)) continue;
                        sp = &car->sub[sel];
                        RotateOffset(sp->f18, 0, sp->f1C, &car->m1);
                        px = car->x + gRotated.vx;
                        py = car->y + gRotated.vy;
                        pz = car->z + gRotated.vz;
                        RotateOffset(0, -0x100, -0x300, &car->m1);
                        size = sp->f22 * car->f442 / 4096;
                        SpawnParticle(px, py, pz, (gRotated.vx >> 5) + car->vx / 2,
                                      (gRotated.vy >> 5) + car->vy / 2, (gRotated.vz >> 5) + car->vz / 2,
                                      0, 0, *gRandomBytes++ / 2, 2, car->r, car->g, car->b, size, size, 0x20);
                    }
                }
            }
            kind = -1;
            if (car->f4D6 != 0) goto set1;
            sel = 0;
            if (car->f31C - car->y < 0x1000 && car->f400 > 0x200) {
            set1:
                sel = 1;
            }
            if (car->f4C8 || (sel && car->f4C5)) {
                kind = 0xF;
                r = 0;
                bl = 0x80;
                ox = *gRandomBytes++;
                oz = *gRandomBytes++;
                g = 0x80;
            } else if (sel) {
                if (car->f4F3 == 1 || car->f4F3 == 2) {
                    kind = 0xB;
                    bl = 0x80;
                    g = 0x80;
                    r = 0x80;
                } else if (car->f4F3 == 4 || car->f4F3 == 0xF) {
                    kind = 0x14;
                    r = D_800ACD15.r;
                    g = D_800ACD15.g;
                    bl = D_800ACD15.b;
                }
                ox = *gRandomBytes++ / 2;
                oz = *gRandomBytes++ / 2;
            }
            if (kind != -1) {
                if (car->f171 == 0 || car->f4D6 != 0) {
                    px = car->x + (*gRandomBytes++ << 5);
                    pz = car->z + (*gRandomBytes++ << 5);
                    if (kind == 0xF) {
                        py = car->f398;
                    } else {
                        py = car->f31C - (u8)*gRandomBytes++ * 8;
                    }
                    size = RandomPart(8) + 0x40;
                } else {
                    sel = (u8)*gRandomBytes++ % car->f171;
                    sp = &car->sub[sel];
                    if (kind == 0xF) {
                        py = car->f398;
                        px = sp->x + (*gRandomBytes++ << 4);
                        pz = sp->z + (*gRandomBytes++ << 4);
                    } else {
                        px = sp->x + *gRandomBytes++ * 4;
                        pz = sp->z + *gRandomBytes++ * 4;
                        if (car->f4D6 != 0) {
                            py = car->f31C;
                        } else {
                            py = sp->y;
                        }
                    }
                    size = sp->f22;
                }
                if (car->f4D6 == 0) size = size * car->f442 / 4096;
                SpawnParticle(px, py, pz, ox, 0, oz, kind == 0xF ? 0 : -3,
                              kind == 0xF ? 0 : (u8)*gRandomBytes++ << 4,
                              kind == 0xF ? 0 : *gRandomBytes++ / 2, kind, r, g, bl, size, size, 0x20);
            }
            if ((gEvent == 2 || (gModeFlags & 9)) && car->f440 > 0x320) {
                kind = gTicks;
                do {
                    if ((u8)*gRandomBytes++ < 0x40) {
                        px = car->f164 + (u8)*gRandomBytes++ * (car->f166 - car->f164) / 256;
                        pz = car->f16A + (u8)*gRandomBytes++ * (car->f168 - car->f16A) / 256;
                        RotateOffset(px, 0, pz, &car->m1);
                        sel = car->f176 / 2;
                        sel += sel * *gRandomBytes++ / 256;
                        size = sel * car->f442 / 4096;
                        SpawnParticle(car->x + gRotated.vx, car->y + gRotated.vy, car->z + gRotated.vz,
                                      0, 0, 0, -0x10, (u8)*gRandomBytes++ << 4, *gRandomBytes++ / 4,
                                      (u8)*gRandomBytes++ < 0x20 ? 0x11 : 3, 0x80, 0x80, 0x80, size, size, 0x20);
                    }
                } while (--kind > 0);
            }
            if (!(car->f354 & 0x1001) && car->f4D6 == 0 && car->f4E7 == -1 && car->f442 > 0x20) {
                if (car->f172 != 0) {
                    kind = (u8)*gRandomBytes++;
                    if (car->f4C4 || car->f4ED || (car->f4AA != 0 && car->f4AA < 0x1E)) {
                        kind >>= 6;
                    } else {
                        kind >>= 3;
                    }
                    if (kind < car->f172) {
                        s2 = &car->sub2[kind];
                        t = s2->type;
                        if (t == 3) t = 1;
                        t6 = 2;
                        t5 = 0;
                        switch (t) {
                        case 0:
                            t6 = 8;
                            bl = 0x80;
                            g = 0x80;
                            r = 0x80;
                            t5 = *gRandomBytes++ / 2;
                            break;
                        case 1:
                            t6 = 4;
                            bl = 0x80;
                            r = (u8)*gRandomBytes++ >> 2;
                            g = (u8)*gRandomBytes++ >> 2;
                            break;
                        case 2:
                            sel = RandomPart(32);
                            r = D_800AC198[sel].r;
                            g = D_800AC198[sel].g;
                            bl = D_800AC198[sel].b;
                            t5 = *gRandomBytes++ / 2;
                            t6 = 5;
                            break;
                        case 4:
                            t6 = 0xA;
                            r = 0xC0;
                            g = 0x80;
                            t5 = *gRandomBytes++ / 2;
                            bl = 0x40;
                            break;
                        }
                        if (s2->bits & 2)
                            px = -0x100;
                        else if (s2->bits & 1)
                            px = 0x100;
                        else
                            px = 0;
                        if (s2->bits & 8)
                            py = -0x100;
                        else if (s2->bits & 4)
                            py = 0x100;
                        else
                            py = 0;
                        if (s2->bits & 0x20)
                            pz = -0x100;
                        else if (s2->bits & 0x10)
                            pz = 0x100;
                        else
                            pz = 0;
                        sel = 0;
                        if (px != 0) sel++;
                        if (py != 0) sel++;
                        if (pz != 0) sel++;
                        if (sel == 1) {
                            sel = 0x1000;
                        } else if (sel == 2) {
                            sel = 0xB4F;
                        } else if (sel == 3) {
                            sel = 0x93C;
                        } else {
                            sel = 0;
                        }
                        RotateOffset(px * sel / 4096, py * sel / 4096, pz * sel / 4096, &car->m2);
                        size = car->f442 / 128 * (((u8)*gRandomBytes++ / 2) + 0x100) / 256;
                        SpawnParticle(s2->x, s2->y, s2->z, (gRotated.vx >> 5) + car->vx / 2,
                                      gRotated.vy >> 5, (gRotated.vz >> 5) + car->vz / 2, -8,
                                      t5 ? (u8)*gRandomBytes++ << 4 : 0, t5, t6, r, g, bl, size, size,
                                      (t6 == 0xA || t6 == 8) ? 0xC : 0x18);
                    }
                } else if (car->f170 != 0 && car->f4A5 != 0xFF) {
                    for (kind = 0; kind < car->f170; kind++) {
                        if ((car->sub[kind].flags & 0x40) && (car->f4AA != 0 || (u8)*gRandomBytes++ < 0x20)) {
                            MulMatrix0(&car->m2, &car->sm[kind], &mat);
                            RotateOffset(0, 0, -0x20, &mat);
                            GetModelPartPos(car->f4A4, kind);
                            SpawnParticle(car->sub[kind].x + gRotated.vx * 4, car->sub[kind].y + gRotated.vy * 4, car->sub[kind].z + gRotated.vz * 4, car->vx / 2 + gRotated.vx / 2 + *gRandomBytes++, gRotated.vy / 2 + *gRandomBytes++, car->vz / 2 + gRotated.vz / 2 + *gRandomBytes++, 0, (u8)*gRandomBytes++ << 4, *gRandomBytes++ / 2, 0xA, 0xC0, 0x80, 0x40, 0x30, 0x30, 0xC);
                        }
                    }
                }
            }
            if (car->f4C4 || car->f4D6 || car->f4ED) {
                RotateOffset(0, -0x60, -0x80, &car->m2);
                size = 0x80;
                if (car->f4D6 == 0) size = car->f442 / 32;
                SpawnParticle(car->x + gRotated.vx + (*gRandomBytes++ << 4),
                              car->y + gRotated.vy + (*gRandomBytes++ << 4),
                              car->z + gRotated.vz + (*gRandomBytes++ << 4),
                              car->vx / 4 + *gRandomBytes++, car->vy / 4 + *gRandomBytes++,
                              car->vz / 4 + *gRandomBytes++, 0, 0, *gRandomBytes++ / 2, 0x11, 0x80, 0x80, 0x80,
                              size, size, 0x20);
            }
            if ((car->f4E6 != -1 && car->f4B5 != 0xF0 && !(car->f4B5 >= 0x3C && car->f4B5 <= 0xB4)) ||
                (car->f4E7 != -1 && car->f4B6 < 0x3C) || (car->f4EE != -1 && car->f442 > 0)) {
                SpawnParticle(car->f330 + (*gRandomBytes++ << 5), car->f338 + (*gRandomBytes++ << 4),
                              car->f340 + (*gRandomBytes++ << 5), *gRandomBytes++ * 2, *gRandomBytes++,
                              *gRandomBytes++ * 2, 0, 0, *gRandomBytes++ / 2, 1, 0x80, 0x80, 0x80, 0x60, 0x60, 0x10);
            }
            if (car->f4E7 != -1 && car->f4B6 >= 0x3C) {
                SpawnParticle(car->f330 + (*gRandomBytes++ << 5), car->f338 + (*gRandomBytes++ << 4),
                              car->f340 + (*gRandomBytes++ << 5), *gRandomBytes++, *gRandomBytes++,
                              *gRandomBytes++, 0, 0, *gRandomBytes++ / 2, 0x11, 0x80, 0x80, 0x80, 0x80, 0x80, 0x20);
            }
        }
    }
}
