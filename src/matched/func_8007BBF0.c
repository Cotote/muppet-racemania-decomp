#include "names.h"
/* UpdatePickups - car/pickup interaction and pickup animation, once per frame.
 * Part 1 (if gDrawFlags & 1 and mode != 0x12): for every car gRacers[] that is active, checks
 * whether any of gNumCameras objects gCameras[] is within +-10000 (near flag), then asks
 * FindNearestNode for a pickup hit in three pickup groups (base 0, 0x30, 0x40 of gPickups[]):
 * collecting sets the pickup to state 3, plays a sound/effect, bumps per-car counters and
 * level flags in gBestTimes[][]. Calls PosePickups when D_800B0EBC && D_800B0B98.
 * Part 2: for all 0xC0 pickups gPickups[]: gravity/bounce, a 4-state fade state machine,
 * then spawns p->count particles via SpawnParticle (three styles by index range), and copies
 * the brightness to D_800C8B61[i + 6].
 * Notes: the 20000 range limit must be a variable (sltu with a hoisted register), `t` doubles as
 * the colour code in part 2 and `hit` as the particle kind (shared stack slot / register);
 * k is reused as every inner counter; the 4th argument of FindNearestNode is loaded into a
 * local before `t` is computed (fixes scheduling and reload registers of the arg setup).
 * Matches byte-for-byte with: GCC 2.7.2 -O2 -G8, maspsx 2.56, GNU as -G0
 *   verify.py: EXACT UpdatePickups: all 5508 bytes identical at 0x8007BBF0
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct {
    int x, y, z;            /* 0x000 */
    u8 pad00C[0x176 - 0x00C];
    short f176;
    u8 pad178[0x330 - 0x178];
    int f330;
    int pad334;
    int f338;
    int pad33C;
    int f340;
    u8 pad344[0x48A - 0x344];
    short f48A;
    u8 pad48C[0x496 - 0x48C];
    u16 f496;
    u8 pad498[0x4AC - 0x498];
    u8 f4AC, f4AD, f4AE, pad4AF;
    u8 f4B0, pad4B1, pad4B2, f4B3;
    u8 pad4B4[0x4C7 - 0x4B4];
    u8 f4C7;
    u8 pad4C8[0x4D0 - 0x4C8];
    s8 f4D0;
    u8 f4D1;
    s8 f4D2;
    u8 f4D3;
    s8 f4D4, f4D5, f4D6, f4D7;
    u8 pad4D8[0x4DD - 0x4D8];
    u8 f4DD;
    u8 pad4DE[0x4E6 - 0x4DE];
    s8 f4E6, f4E7;
    u8 pad4E8[0x4EE - 0x4E8];
    s8 f4EE;
    u8 pad4EF[2];
    s8 f4F1;
    u8 pad4F2[2];
    u8 f4F4;
    u8 pad4F5[0x4F9 - 0x4F5];
    s8 f4F9;
    u8 pad4FA[2];
    u8 f4FC;
    u8 pad4FD[0x504 - 0x4FD];
} Car;

typedef struct {
    u8 pad00[0x34];
    int x, y, z;
    u8 pad40[0x70 - 0x40];
} Obj70;

typedef struct {
    int x;          /* 0x00 */
    int y;          /* 0x04 */
    int z;          /* 0x08 */
    int floor;      /* 0x0C */
    int vy;         /* 0x10 */
    short state;    /* 0x14 */
    u16 bright;     /* 0x16 */
    u16 speed;      /* 0x18 */
    short timer;    /* 0x1A */
    short pad1C;
    u8 count;       /* 0x1E */
    u8 type;        /* 0x1F */
} Pickup;

typedef struct { short a, b, c; u16 flags; } Flag8;
typedef struct { u8 b; u8 pad[0x2F]; } Rec30;

s8 D_800B0A52;
s8 D_800B0B60;
s8 D_800B0B98;
s8 D_800B0EBC;

extern u8 D_800AC178[];
extern short D_800B07E6;
extern u8 D_800B0803;
extern int gTicks;
extern s8 *gRandomBytes;
extern short gNumExtraRacers;
extern short gMode;
extern u16 gDrawFlags;
extern short gNumRacers;
extern short gNumCameras;
extern s8 D_800B0E32;
extern s8 D_800B0E38;
extern u32 D_800C3068;
extern Car gRacers[];
extern u8 D_800C356F;
extern Obj70 gCameras[];
extern Rec30 D_800C8B61[];
extern int D_800D1C78;
extern int D_800D1C90;
extern int D_800D1C94;
extern Flag8 gBestTimes[][4];
extern Pickup gPickups[];

extern void PosePickups();
extern void SetRacerRumble(Car *, int);
extern void PlaySound(int, int, int, int);
extern void PlaySoundAt(int, int, int, int, int, int, int);
extern short FindNearestNode(int, int, int, int, int, int, int);
extern void SpawnParticle(int, int, int, int, int, int, int, int, int, int, u8, u8, u8, int, int, int);
extern int rand();

#define FLAGS (gBestTimes[D_800B0E38][D_800B0E32].flags)
#define SFX() PlaySound(0x24, 0x1388, 0x80, 0x80)

static inline int IsFarFromCameras(int x, int y, int z, int r) {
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

void UpdatePickups(void) {
    /* DECLS-BEGIN */
    u32 t;
    Car *car;
    Pickup *p;
    short i;
    short k;
    int px;
    int py;
    int pz;
    s8 near;
    int far;
    short hit;
    u32 lim;
    int q;
    /* DECLS-END */

    if ((gDrawFlags & 1) && gMode != 0x12) {
        for (i = 0, car = gRacers; i < gNumRacers + gNumExtraRacers; i++, car++) {
            if (car->f4D6 == 0 && (car->f4E6 == -1 || car->f4B3 != 0) && car->f4E7 == -1 && car->f4F1 == -1) {
                px = car->f330 >> 5;
                py = car->f338 >> 5;
                pz = car->f340 >> 5;
                far = IsFarFromCameras(car->x >> 5, car->y >> 5, car->z >> 5, 10000);
                near = far == 0;
                if (D_800B0B60 != 0) {
                    q = D_800D1C94;
                    t = car->f176 + 0x80;
                    k = FindNearestNode(px, py, pz, q, 0x20, 0, t);
                    if (k != -1 && gPickups[k].state == 1 && D_800C3068 < t) {
                        if (!(car->f496 & 0x60)) {
                            if (car->f4D4 == -1) {
                                car->f4D0 = -1;
                                car->f4D1 = D_800AC178[rand() / 1024];
                                hit = 1;
                                car->f4D4 = 0;
                            } else if (car->f4D5 == -1) {
                                car->f4D2 = -1;
                                car->f4D3 = D_800AC178[rand() / 1024];
                                hit = 1;
                                car->f4D5 = 0;
                            } else if (D_800B07E6 != 0 && car->f4D7 == 0) {
                                hit = 1;
                            } else {
                                goto miss;
                            }
                        } else {
                        miss:
                            hit = 0;
                            if (gPickups[k].floor - gPickups[k].y < 0x1000) {
                                gPickups[k].vy -= 0x180;
                            }
                        }
                        if (hit) {
                            if (D_800B07E6 != 0 && car->f4D7 == 0 && car->f4C7 == 0 && !(FLAGS & 8)) {
                                if (++car->f4AD == D_800B0B60) {
                                    D_800B0803 = 2;
                                    SFX();
                                    FLAGS |= 8;
                                    car->f4F9 = -0x80;
                                    car->f4C7 = 1;
                                    car->f4DD |= 2;
                                    car->f496 |= 1;
                                }
                            }
                            gPickups[k].state = 3;
                            gPickups[k].speed = 0;
                            if (near) {
                                gPickups[k].count = 5;
                            }
                            SetRacerRumble(car, 0x96);
                            PlaySoundAt(0x16, 0x1600, 0x70, car->x, car->y, car->z, -1);
                        }
                    }
                }
                if (D_800B07E6 != 0 && D_800B0EBC != 0 && D_800B0B98 != 0) {
                    q = D_800D1C78;
                    t = car->f176 + 0x80;
                    k = FindNearestNode(px, py, pz, q, 0x20, 0, t);
                    if (k != -1) {
                        k += 0x30;
                        if (gPickups[k].state == 1 && D_800C3068 < t) {
                            if (k >= D_800B0EBC + 0x30 && k < D_800B0EBC + 0x30 + D_800B0B98) {
                                if (D_800C356F == 0) {
                                    if (car->f496 & 0x40) {
                                        car->f4DD |= 1;
                                        car->f4EE = k - ((u8)D_800B0EBC + 0x30);
                                        D_800B0803 = 8;
                                        SFX();
                                        FLAGS |= 0x20;
                                    } else if (car->f4D7 == 0) {
                                        car->f4FC = 0xC;
                                        car->f4B0 = 0;
                                    }
                                }
                            } else if (car->f4D7 == 0 && car->f4C7 == 0) {
                                if (k >= D_800B0EBC + 0x30 + D_800B0B98) {
                                    if (k == D_800B0EBC + 0x30 + D_800B0B98) {
                                        D_800B0803 = 0x10;
                                        FLAGS |= 0x80;
                                        SFX();
                                        car->f4DD |= 8;
                                    }
                                } else {
                                    int r;
                                    car->f4AC++;
                                    r = (u8)*gRandomBytes++;
                                    if (r < 0x55) {
                                        car->f4DD |= 2;
                                    } else if (r < 0xAA) {
                                        car->f4DD |= 4;
                                    }
                                    car->f4DD |= 8;
                                    if (car->f4AC == D_800B0EBC) {
                                        D_800B0803 = 1;
                                        SFX();
                                        FLAGS |= 4;
                                        car->f4C7 = 1;
                                        car->f4F9 = -0x80;
                                        car->f496 |= 1;
                                    }
                                }
                                gPickups[k].state = 3;
                                gPickups[k].speed = 0;
                                if (near) {
                                    gPickups[k].count = 5;
                                }
                                SetRacerRumble(car, 0x96);
                                PlaySoundAt(0x16, 0x1600, 0x70, car->x, car->y, car->z, -1);
                            }
                        }
                    }
                }
                if (D_800B0A52 != 0) {
                    q = D_800D1C90;
                    t = car->f176 + 0x60;
                    k = FindNearestNode(px, py, pz, q, 0x20, 0, t);
                    if (k != -1) {
                        k += 0x40;
                        if (gPickups[k].state == 1 && D_800C3068 < t) {
                            if (!(car->f496 & 0x60) && (car->f48A < 0x1A4 || (D_800B07E6 != 0 && car->f4D7 == 0))) {
                                if (D_800B07E6 != 0 && car->f4D7 == 0 && car->f4C7 == 0 && !(FLAGS & 0x10)) {
                                    if (++car->f4AE == D_800B0A52) {
                                        D_800B0803 = 4;
                                        SFX();
                                        FLAGS |= 0x10;
                                        car->f4F9 = -0x80;
                                        car->f4C7 = 1;
                                        car->f4DD |= 2;
                                        car->f496 |= 1;
                                    }
                                }
                                if (gMode != 7 || car->f4D7 < gNumRacers) {
                                    car->f48A += 0xC;
                                }
                                if (car->f48A > 0x1A4) {
                                    car->f48A = 0x1A4;
                                }
                                gPickups[k].state = 3;
                                gPickups[k].speed = 0;
                                car->f4F4 = gPickups[k].type;
                                if (near) {
                                    gPickups[k].count = 7;
                                }
                                SetRacerRumble(car, 0x64);
                                PlaySoundAt(0x18, 0x1538, 0x70, car->x, car->y, car->z, -1);
                            } else {
                                if (gPickups[k].floor - gPickups[k].y < 0x1000) {
                                    gPickups[k].vy -= 0x180;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if (D_800B0EBC != 0 && D_800B0B98 != 0) {
        PosePickups();
    }
    if (gMode != 0x12) {
        p = gPickups;
        for (i = 0; i < 0xC0; i++, p++) {
            if (p->state != 0) {
                int lim;
                k = gTicks;
                lim = p->floor;
                do {
                    p->vy += 0x60;
                    p->y += p->vy;
                    if (p->y > lim) {
                        p->y = lim;
                        p->vy = -p->vy / 2;
                    }
                } while (--k > 0);
            }
            switch (p->state) {
            case 2:
                if (D_800B07E6 == 0 && !(i >= 0x30 && i < 0x40)) {
                    if (p->timer == 0) {
                        p->state = 4;
                        p->speed = 0;
                    } else {
                        p->timer -= gTicks;
                        if (p->timer < 0) {
                            p->timer = 0;
                            if (i >= 0x40) {
                                do {
                                    k = (u8)*gRandomBytes++ >> 6;
                                } while (k == p->type);
                                p->type = k;
                            }
                        }
                    }
                }
                p->bright = 0;
                break;
            case 1:
                if (i >= 0x30 && i < 0x40 && D_800B07E6 == 0) {
                    p->state = 2;
                    p->bright = 0;
                } else {
                    p->bright = 0x80;
                }
                break;
            case 3:
                k = gTicks;
                do {
                    p->speed--;
                    p->bright += p->speed;
                } while (--k > 0);
                if ((short)p->bright <= 0) {
                    p->state = 2;
                    p->bright = 0;
                    p->timer = 0x1E;
                }
                break;
            case 4:
                k = gTicks;
                do {
                    p->speed++;
                    p->bright += p->speed;
                } while (--k > 0);
                if ((short)p->bright >= 0x80) {
                    p->state = 1;
                    p->bright = 0x80;
                }
                break;
            }
            if (p->count != 0) {
                if (i < 0x30) {
                    for (k = 0; k < p->count; k++) {
                        px = p->x << 5;
                        py = p->y;
                        pz = p->z << 5;
                        SpawnParticle(px, py, pz, *gRandomBytes++ * 2, p->vy - (u8)*gRandomBytes++ * 2 - 0x80,
                                      *gRandomBytes++ * 2, 0x20, (u8)*gRandomBytes++ << 4, *gRandomBytes++ / 4, 1,
                                      ((s8)(u8)*gRandomBytes++ >> 1) - 0x80, ((s8)(u8)*gRandomBytes++ >> 1) - 0x80,
                                      ((s8)(u8)*gRandomBytes++ >> 1) - 0x80, 0x60, 0x60, 0x20);
                    }
                    p->count = 0;
                } else if (i >= 0x40) {
                    s8 big;
                    int cb, cr, cg;
                    cb = 0x80;
                    big = 0;
                    cg = 0x80;
                    cr = 0x80;
                    switch (p->type) {
                    case 0:
                        t = 0xC;
                        cr = 0xA0;
                        cg = 0;
                        cb = 0xA0;
                        break;
                    case 1:
                        t = 0x18;
                        big = 1;
                        break;
                    case 2:
                        t = 0x1A;
                        big = 1;
                        break;
                    case 3:
                        t = 0xC;
                        cr = 0xC0;
                        cg = 0;
                        cb = 0;
                        break;
                    }
                    px = p->x << 5;
                    py = p->y;
                    pz = p->z << 5;
                    for (k = 0; k < p->count; k++) {
                        if (k < 2) {
                            hit = 0xD;
                        } else {
                            hit = t;
                            if (k == p->count - 1 && p->type == 1) {
                                hit = 0x19;
                            }
                        }
                        SpawnParticle(px + *gRandomBytes++ / 16 * 4, py + *gRandomBytes++ / 16 * 4,
                                      pz + *gRandomBytes++ / 16 * 4, *gRandomBytes++, p->vy + *gRandomBytes++,
                                      *gRandomBytes++, 8,
                                      (k < 2 || big) ? (u8)*gRandomBytes++ << 4 : 0,
                                      (k < 2 || big) ? *gRandomBytes++ / 2 : 0,
                                      hit,
                                      (hit == 0xD || hit == 0x19) ? 0x80 : cr,
                                      (hit == 0xD || hit == 0x19) ? 0x80 : cg,
                                      (hit == 0xD || hit == 0x19) ? 0x80 : cb,
                                      0x30, 0x30, 0x18);
                    }
                    p->count = 0;
                } else {
                    for (k = 0; k < p->count; k++) {
                        px = p->x << 5;
                        py = p->y;
                        pz = p->z << 5;
                        SpawnParticle(px, py, pz, *gRandomBytes++ * 2, p->vy - (u8)*gRandomBytes++ * 2 - 0x80,
                                      *gRandomBytes++ * 2, 0x20, (u8)*gRandomBytes++ << 4, *gRandomBytes++ / 4, 1,
                                      ((s8)(u8)*gRandomBytes++ >> 2) + 0x60, ((s8)(u8)*gRandomBytes++ >> 2) + 0x60,
                                      ((s8)(u8)*gRandomBytes++ >> 2) + 0x60, 0x30, 0x30, 0x20);
                    }
                    p->count = 0;
                }
            }
            D_800C8B61[i + 6].b = p->bright;
        }
    }
}
