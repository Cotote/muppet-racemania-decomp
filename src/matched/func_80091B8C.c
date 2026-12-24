#include "common.h"
/* UpdateBarrels - per-frame track objects for two levels. Level 0x10: 20 bouncing barrels that a nearby
 * racer (or one of 4 other movers) kicks up, then gravity/bounce per frame tick, placed as models
 * 0x68+2i / 0x69+2i. Level 0xC: three spinning angles and a drifting offset, then a 7x4 grid of models
 * that grow toward a target size (bigger for the selected slot) and are hidden when far from the camera. */
typedef struct { int x, y, z; } Obj;
typedef struct { int x, pad4, z; char padC[0x2E - 0xC]; u8 on; char pad2F[0x48 - 0x2F]; } Mover;
typedef struct { int x, pad4, z; char padC[0x504 - 0xC]; } Racer;
typedef struct { u16 f; char pad[6]; } Cell;
typedef struct { char pad[0x2C]; int z; } View;

void ScaleObject(int, int, int, int);
void RotateObject(int, int, int, int);
void MoveObjectTo(int, int, int, int);

short D_800B0A24;
short D_800B0A26;
short D_800B0A28;
int D_800B0A2C;
extern short gSinTable[];
extern short D_800AD0D4[7][4];
extern int gTicks;
extern short gMode;
extern int gFrameCount;
extern short gNumRacers;
extern s8 gMenuCursor;
extern s8 D_800B0E25;
extern View *gCamera;
extern Racer gRacers[];
extern short D_800DD6C0[];
extern Mover gProjectiles[];
extern Obj D_800DDD90[];
extern Cell gCourseFlags[7][4];

void UpdateBarrels(void) {
    short i, k, t, a, b;
    int n;
    short s3, fp;
    int z, x, s4;
    int y;
    char unused[8];

    switch (gMode) {
    case 0x10:
        for (i = 0; i < 20; i++) {
            if (D_800DDD90[i].y == 0 && D_800DD6C0[i] < 0x40) {
                for (k = 0; k < gNumRacers; k++) {
                    if (abs(gRacers[k].x - D_800DDD90[i].x) < 0x4000 &&
                        abs(gRacers[k].z - D_800DDD90[i].z) < 0x8000) {
                        D_800DD6C0[i] = -0x600;
                        goto kicked;
                    }
                }
                for (k = 0; k < 4; k++) {
                    if (gProjectiles[k].on != 0 && abs(gProjectiles[k].x - D_800DDD90[i].x) < 0x4000 &&
                        abs(gProjectiles[k].z - D_800DDD90[i].z) < 0x8000) {
                        D_800DD6C0[i] = -0x400;
                        break;
                    }
                }
            }
        kicked:
            k = gTicks;
            do {
                D_800DD6C0[i] += 0x30;
                if (D_800DD6C0[i] > 0x6000)
                    D_800DD6C0[i] = 0x6000;
                D_800DDD90[i].y += D_800DD6C0[i];
                if (D_800DDD90[i].y > 0) {
                    D_800DDD90[i].y = 0;
                    D_800DD6C0[i] = -D_800DD6C0[i] / 2;
                }
            } while (--k > 0);
            n = (short)(i * 2 + 0x68);
            MoveObjectTo(n, D_800DDD90[i].x >> 5, D_800DDD90[i].y >> 5, D_800DDD90[i].z >> 5);
            MoveObjectTo(n | 1, D_800DDD90[i].x >> 5, D_800DDD90[i].y >> 5, D_800DDD90[i].z >> 5);
        }
        break;
    case 0xC:
        D_800B0A24 = (D_800B0A24 + gTicks * 35) & 0xFFF;
        D_800B0A26 = (D_800B0A26 + gTicks * 25) & 0xFFF;
        D_800B0A28 = (D_800B0A28 + gTicks * 45) & 0xFFF;
        D_800B0A2C += ((D_800B0E25 << 16) - D_800B0A2C) / 8;
        z = -25000;
        fp = 0;
        s3 = 1;
        y = -2500;
        for (i = 0; i < 7; i++, z += 10000) {
            if (abs(z - (gCamera->z >> 5)) > 0x4000) {
                ScaleObject(i * 2 + 0xA0, 0, 0, 0);
                ScaleObject(i * 2 + 0xA1, 0, 0, 0);
            } else {
                ScaleObject(i * 2 + 0xA0, 0x1000, 0x1000, 0x1000);
                ScaleObject(i * 2 + 0xA1, 0x1000, 0x1000, 0x1000);
                RotateObject(i * 2 + 0xA0, 0, (gFrameCount & 0x3FF) * 4, 0);
                RotateObject(i * 2 + 0xA1, 0, (gFrameCount & 0x3FF) * 4, 0);
            }
            x = 0xA000 - D_800B0A2C;
            x >>= 5;
            a = D_800B0A26;
            b = gSinTable[D_800B0A28] / 128;
            for (k = 0; k < 4; k++, x += 0x800) {
                s4 = 0x300;
                if (i == gMenuCursor && k == D_800B0E25)
                    s4 = 0xE00;
                t = gTicks;
                do {
                    D_800AD0D4[i][k] += (s4 - D_800AD0D4[i][k]) / 16;
                } while (--t > 0);
                if (abs(z - (gCamera->z >> 5)) <= 0x4000)
                    s4 = D_800AD0D4[i][k];
                else
                    s4 = 0;
                if (gCourseFlags[i][k].f & 1) {
                    ScaleObject(s3, s4, s4, s4);
                    RotateObject(s3, 0x100, a, b);
                    MoveObjectTo(s3, x, z, y + 0x200);
                    s3++;
                    ScaleObject(s3, s4, s4, s4);
                    RotateObject(s3, 0x100, a, b);
                    MoveObjectTo(s3, x, z, y + 0x200);
                    s3++;
                } else {
                    ScaleObject(s3++, 0, 0, 0);
                    ScaleObject(s3++, 0, 0, 0);
                    ScaleObject(fp + 0x39, s4, s4, s4);
                    RotateObject(fp + 0x39, 0x100, gSinTable[D_800B0A26] / 64, b);
                    MoveObjectTo(fp + 0x39, x, z, y + 0x200);
                    fp++;
                }
            }
        }
        for (; fp < 22; fp++)
            ScaleObject(fp + 0x39, 0, 0, 0);
        break;
    }
}
