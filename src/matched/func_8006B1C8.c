#include "names.h"
/* Keys: the row is centred with `-((gNumRacers - 1) * step) / 2` (this form of the sum gives both the original registers and,
 * through the two folded divisions, the original frame size); the three easing loops are the inlined EaseTo2, EaseTo3 and
 * EaseRacerTilt; that maths is duplicated in both branches; `if (E2 & 0x80) v = 1; else v = ...` keeps the re-test; the bit test
 * is assigned to a spare int (k) so it is not turned into a shift. */
/* PlaceMenuRacers - places the racers on the start grid (rows of D_800B0F19 racers, x step `step`)
 * and resets their per-race state; eases the camera/pose shorts toward the spring values. */
typedef struct {
    int x, y, z;          /* 0x00 */
    short fC, fE, f10, f12;
    char pad14[0x348 - 0x14];
    int f348;
    char pad34C[0x354 - 0x34C];
    int f354;
    char pad358[0x3A0 - 0x358];
    int q[16];            /* 0x3A0 */
    char pad3E0[0x414 - 0x3E0];
    short w[6];           /* 0x414 */
    char pad420[0x442 - 0x420];
    short f442;
    char pad444[0x450 - 0x444];
    short f450, f452, f454, f456, f458, f45A, f45C;
    char pad45E[0x46A - 0x45E];
    short f46A, f46C, f46E;
    char pad470[0x504 - 0x470];
} Player;
typedef struct { int a, b; } Pair8;
typedef struct { signed char a, b; } Sel;
extern signed char D_800B07CB;
extern unsigned char D_800B07D4;
extern unsigned short gModeFlags;
extern short D_800B0A64;
extern unsigned short gTicks;
extern short gNumRacers;
extern Sel gMenuCursor[];
extern signed char D_800AC6A4[];
extern signed char D_800AC6C0[];
extern unsigned char D_800C1E30[];
extern Player gRacers[];
extern Pair8 gRankOrder[];
extern int D_800E02BC;
extern int gVehicleUnlocks[][2];
signed char D_800B0F19;
void StepSprings(int *, int, int, int);
void UpdateRacerParts(Player *, int);
void UpdateRacerPoses(Player *, int);

static inline void EaseTo2(short *x, short *y, short tx, short ty, short div) {
    short n = gTicks;

    do {
        *x += (tx - *x) / div;
        *y += (ty - *y) / div;
    } while (--n > 0);
}

static inline void EaseTo3(short *x, short *y, short *z, short tx, short ty, short tz, short div) {
    short n = gTicks;

    do {
        *x += (tx - *x) / div;
        *y += (ty - *y) / div;
        *z += (tz - *z) / div;
    } while (--n > 0);
}

static inline void EaseRacerTilt(Player *o) {
    short n;

    if (!(o->f354 & 1)) {
        n = gTicks;
        do {
            o->f450 += (o->q[0] / 64 - o->f450) / 4;
            o->f452 += (o->q[6] / 64 - o->f452) / 4;
        } while (--n > 0);
    }
}

void PlaceMenuRacers(void) {
    int step;
    int x, y;
    short f442, fC;
    short i;
    int v;
    Player *p;
    short a, b; signed char c;
    int k;

    if (D_800B07CB != 0) {
        step = 0xC000;
        x = (D_800B07CB == 2) ? -0x6000 : 0;
        y = 0x1800;
        f442 = 0xC00;
        fC = 0;
        D_800B0F19 = (D_800B07CB == 2) ? 2 : 1;
    } else {
        step = 0x3400;
        if (D_800B0A64 == 1) {
            step = 0x3000;
            y = -0xF00;
            f442 = 0x600;
            fC = 0x180;
            x = -((gNumRacers - 1) * step) / 2;
            D_800B0F19 = gNumRacers;
        } else {
            y = 0xC00;
            f442 = 0x700;
            fC = 0xC0;
            x = -((gNumRacers - 1) * step) / 2;
            D_800B0F19 = gNumRacers;
        }
    }
    for (i = 0; i < D_800B0F19; i++) {
        if (D_800B07CB != 0)
            p = &gRacers[i];
        else if (D_800B0A64 == 1)
            p = &gRacers[gRankOrder[i].a];
        else
            p = &gRacers[D_800C1E30[i]];
        p->z = 0x8000;
        p->x = x;
        p->y = y;
        p->f12 = 0x4001;
        p->f348 = 0;
        p->f46A = 0;
        p->f46C = 0;
        p->f46E = 0;
if (D_800B07CB != 0) { if (gModeFlags & 0x80) v = 1; else v = D_800E02BC & (1 << D_800AC6A4[gMenuCursor[i].a]); }
if (D_800B07CB != 0 && v == 0) { p->w[5] = 0; p->w[3] = 0; p->w[1] = 0; } else { p->w[5] = 0x1000; p->w[3] = 0x1000; p->w[1] = 0x1000; }
if (D_800B07CB != 0 && (v == 0 || (!(gModeFlags & 0x80) && (c = D_800AC6C0[gMenuCursor[i].b], (k = gVehicleUnlocks[D_800AC6A4[gMenuCursor[i].a]][c / 32] & (1 << (c & 0x1F))) == 0)))) { p->w[4] = 0; p->w[2] = 0; p->w[0] = 0; } else { p->w[4] = 0x1000; p->w[2] = 0x1000; p->w[0] = 0x1000; }
        p->fC = fC;
        p->f10 = 0;
        p->f442 = f442;
        p->fE = D_800B07D4 * 16;
        StepSprings(p->q, 0, 0x40, -1);
        EaseTo2(&p->f454, &p->f456, p->q[1] / 64, p->q[7] / 64, 4);
        EaseTo3(&p->f458, &p->f45A, &p->f45C, p->q[2] / 64, p->q[14] / 64, p->q[8] / 64, 4);
        EaseRacerTilt(p);
        x += step;
    }
    UpdateRacerParts(gRacers, D_800B0F19);
    UpdateRacerPoses(gRacers, D_800B0F19);
}
