/* DrawMenuCrowd - attract/menu scene: animates a 5x5 grid of idle characters (random poses on a timer) and, for
 * the cells next to the cursor, poses the shared racer object there and draws it.
 * The racer object is the spare slot gRacers[5]. */
#include "common.h"
typedef struct {
    int x, y, z;
    int f0C;
    int f10, f14;
    u8 pad18[0x28 - 0x18];
    int f28, f2C;
    u8 pad30[0x44 - 0x30];
    int f44;
    u8 pad48[0x54 - 0x48];
    short r[5];             /* 0x54 */
    short timer;            /* 0x5E */
    s8 state;               /* 0x60 */
    u8 pad61[3];
} Idle;
typedef struct {
    int x, y, z;
    short fC, fE, f10;
    u16 flags;              /* 0x012 */
    u8 pad14[0x1CC - 0x14];
    MATRIX m1CC;
    MATRIX mtx;             /* 0x1EC */
    u8 pad20C[0x330 - 0x20C];
    int f330;
    u8 pad334[4];
    int f338;
    u8 pad33C[4];
    int f340;
    u8 pad344[4];
    int f348;
    u8 pad34C[0x414 - 0x34C];
    short f414, f416, f418, f41A, f41C, f41E;
    u8 pad420[0x454 - 0x420];
    short f454, f456, f458, f45A, f45C;
    u8 pad45E[0x46A - 0x45E];
    short f46A, f46C, f46E;
    u8 pad470[0x4A4 - 0x470];
    u8 f4A4, f4A5;
    u8 pad4A6[0x4B4 - 0x4A6];
    u8 f4B4;
    u8 pad4B5[0x504 - 0x4B5];
} Racer;
typedef struct { u8 pad[4]; short f4; } Model;
typedef struct { u8 pad[0x6C]; } Skel;
extern short gSinTable;
extern short *gCosTable;
extern Idle D_800B3B78[];
extern Racer gRacers[];
extern int gTicks;
extern u8 *gRandomBytes;
extern s8 gCharacterGrid[5][5];
extern u8 D_800C3028[];
extern s8 gMenuCursor, D_800B0E25;
extern int D_800E02BC;
extern Model *gModelGroups[];
extern Skel D_800BC6C0[];
extern void StepSprings(int *, int, int, int);
extern void EaseTo2(short *, short *, int, int, int);
extern void EaseTo3(short *, short *, short *, int, int, int, int);
extern void MakeMatrixZY(int, int, MATRIX *);
extern void MulMatrix0(MATRIX *, void *, MATRIX *);
extern void UpdateRacerParts(Racer *, int);
extern void DrawRacerModel(Racer *, int);
int abs(int);

void DrawMenuCrowd(void) {
    MATRIX m, rm;
    Idle *g;
    Racer *r;
    short i, j;
    short c, s;
    short k;
    s8 n;
    int a, v;
    r = &gRacers[5];
    r->f4B4 = 8;
    r->f348 = 0;
    r->f46A = 0;
    r->f46C = 0;
    r->f46E = 0;
    r->fE = 0;
    s = gSinTable >> 2;
    c = *gCosTable >> 2;
    m.m[0][0] = c;
    m.m[1][0] = 0;
    m.m[2][0] = -s;
    m.m[0][1] = 0;
    m.m[1][1] = 0x1000;
    m.m[2][1] = 0;
    m.m[0][2] = s;
    m.m[1][2] = 0;
    m.m[2][2] = c;
    g = D_800B3B78;
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 5; j++, g++) {
            if (g->timer != 0) {
                g->timer -= gTicks;
                if (g->timer <= 0) {
                retry:
                    k = (u8)(*gRandomBytes++ / 86);
                    if (k == g->state)
                        goto retry;
                    if (k == 1 && j == 4)
                        goto retry;
                    if (k == 2 && j == 0)
                        goto retry;
                    g->state = k;
                    g->timer = *gRandomBytes++ + 60;
                }
            }
            a = 0;
            switch (g->state) {
            case 0:
                break;
            case 1:
                a = -0xC000;
                break;
            case 2:
                a = 0xC000;
                break;
            }
            StepSprings(&g->f0C, a, 0, -1);
            EaseTo2(&g->r[0], &g->r[1], g->f10 / 64, g->f28 / 64, 4);
            EaseTo3(&g->r[2], &g->r[3], &g->r[4], g->f14 / 64, g->f44 / 64, g->f2C / 64, 4);
            n = gCharacterGrid[i][j];
            if (n != -1 && D_800C3028[n] != 0xFF && abs(i - gMenuCursor) < 2 && abs(j - D_800B0E25) < 2) {
                v = 1 << n;
                k = ((D_800E02BC & v) != 0) << 12;
                r->f416 = k;
                r->f414 = k;
                r->f41A = k;
                r->f418 = k;
                r->f41E = k;
                r->f41C = k;
                r->x = r->f330 = g->x;
                r->y = r->f338 = g->y;
                r->z = r->f340 = g->z;
                r->f4A4 = 0xFF;
                r->f4A5 = D_800C3028[n];
                r->f454 = g->r[0];
                r->f456 = g->r[1];
                r->f458 = g->r[2];
                r->f45A = g->r[3];
                r->f45C = g->r[4];
                MakeMatrixZY((r->f456 / 2) & 0xFFF, (r->f454 / 2) & 0xFFF, &rm);
                MulMatrix0(&m, &rm, &r->m1CC);
                UpdateRacerParts(r, 1);
                MulMatrix0(&r->m1CC, &D_800BC6C0[gModelGroups[r->f4A5]->f4], &r->mtx);
                r->flags |= 0x4000;
                DrawRacerModel(r, 1);
            }
        }
    }
}
