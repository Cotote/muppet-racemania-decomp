#include "common.h"
/* AddWorldSprites - queues the per-frame world sprites near the camera: each racer's kart shadow/
 * wheels (AddRacerShadows) and boost glows, the four rotating bonus-item rings (D_800E2370), the
 * pick-ups (gPickups), the remaining checkpoint markers, level-22 lamps (D_800D15A0), the
 * effect slots (gWeatherDrops), the boost pads/ramps markers and the level-20 target. */
typedef struct {
    char pad0[0x330];
    int x;
    char pad334[4];
    int y;
    char pad33C[4];
    int z;
    char pad344[0x442 - 0x344];
    short f442;
    char pad444[0x4B4 - 0x444];
    u8 f4B4;
    char pad4B5[0x4D6 - 0x4B5];
    s8 f4D6;
    char pad4D7[0x504 - 0x4D7];
} Player;
typedef struct {
    char pad0[0x28];
    int f28;
    char pad2C[4];
    int f30, f34;
    char pad38[4];
    int f3C;
    char pad40[0x14];
    u16 f54;
} Cam;
typedef struct { int x, y, z; char padC[0xA]; short f16; char pad18[7]; u8 f1F; } Ring;
typedef struct { int x, y, z; char padC[0xA]; short f16; char pad18[8]; } Pick;
typedef struct { u8 u, v, w, h, f4, f5, f6, f7; } Tex;
typedef struct { int x, y, z; } P3;
typedef struct { int vx, vy, vz, pad; } VECTOR;
typedef struct { int n; P3 e[1]; } P3Tbl;
typedef struct { int f0, f4, f8; char padC[4]; int f10, f14, f18; char pad1C[0xB]; s8 f27; char pad28[4]; } Lamp;
typedef struct {
    int x, y, z;
    char padC[4];
    int f10;
    short f14;
    char pad16[2];
    u16 f18;
    u8 f1A, f1B, f1C, pad1D, f1E, f1F, f20, f21, f22, f23, f24, f25;
    char pad26[3];
    u8 f29;
    char pad2A[2];
} Fx;
typedef struct { int x, y, z; char padC[0xC]; } E18;
typedef struct { int n; E18 e[1]; } Pad18;
typedef struct { int x, y, z; char padC[0x18]; } E24;
typedef struct { int n; E24 e[1]; } Pad24;
extern Player gRacers[];
extern Cam *gCamera;
extern short gNumRacers, gNumExtraRacers, gMode, gEvent, D_800B07E6;
extern u16 gDrawFlags;
extern int gCourse, gFrameCount;
short D_800B07B8, D_800B07BA, D_800B07BC, D_800B07BE, D_800B07C0, D_800B07C2, D_800B07C4, D_800B07C6;
s8 D_800B0A52;
s8 D_800B0B60;
s8 D_800B0EBC;
s8 D_800B0B98;
extern s8 gSplitScreen;
extern Ring D_800E2370[];
extern u16 D_800B0B90[];
extern Tex D_800AC1B8[];
extern Pick gPickups[];
extern u16 *D_800D1C94;
extern u16 D_800C3A42;
extern P3Tbl *D_800D1C78;
extern s8 D_800B0E00;
extern Lamp D_800D15A0[];
extern u8 D_800B0ACA;
extern Fx gWeatherDrops[];
extern u8 D_800B0C68, D_800B0DC6;
extern Pad18 *D_800D1C7C;
extern Pad24 *D_800D1C9C;
extern int gChicken, D_800CB65C, D_800CB660;
extern short D_800CB678;
extern short gSinTable[];
extern short *gCosTable;
void AddRacerShadows(Player *);
void AddSprite3D();
void DrawLine3D();
void AddGlow3D();
void AddAngledSprite3D();

#define NEAR(d, r) ((d) >= -(r) && (d) <= (r))

void AddWorldSprites(void) {
    Player *p;
    short i, j;
    int a, ang;
    short f;
    Ring *q;
    Pick *k;
    P3 *e;
    Tex *t;
    short h;
    int x, y, z;
    Fx *fx;
    E18 *b;
    E24 *c;
    int *pi;
    VECTOR unused; /* never referenced: the original frame has these 16 bytes */

    p = gRacers;
    for (i = 0; i < gNumRacers + gNumExtraRacers; i++, p++) {
        if (!(gDrawFlags & 1))
            continue;
        if (!NEAR(p->x - gCamera->f28, 0x9C400) || !NEAR(p->z - gCamera->f30, 0x9C400))
            continue;
        if (p->f4B4 >= 0x10 && gCourse != 0x1E)
            AddRacerShadows(p);
        if (p->f4D6 == 0)
            continue;
        AddSprite3D(p->x >> 5, p->y >> 5, p->z >> 5, (0x1000 - p->f442) * D_800B07BE / 4096,
                      (0x1000 - p->f442) * D_800B07BE / 4096, 0, (gFrameCount & 0x3F) << 6, 0xA0, 0xC0, 0x1F, 0x1F,
                      D_800B07B8, D_800B07BA, D_800B07BC, 0x15, 0xE, 0x120, 0);
        AddSprite3D(p->x >> 5, p->y >> 5, p->z >> 5, (0x1000 - p->f442) * D_800B07C6 / 4096,
                      (0x1000 - p->f442) * D_800B07C6 / 4096, 0, 0xFFF - ((gFrameCount & 0x3F) << 6), 0xA0, 0xC0, 0x1F,
                      0x1F, D_800B07C0, D_800B07C2, D_800B07C4, 0x15, 0xE, 0x120, -1);
    }
    if (gMode == 0x12)
        return;
    if (D_800B0A52 != 0) {
        if (gSplitScreen != 0 || gEvent == 3)
            f = 0x60;
        else
            f = 0x160;
        j = 0;
    outer:
        {
            q = &D_800E2370[j];
            ang = (gCamera->f54 + D_800B0B90[j]) & 0xFFF;
            for (i = j; i < D_800B0A52; i += 4, q += 4) {
                if (f & 0x100) {
                    if (!NEAR(q->x - gCamera->f34, 20000) || !NEAR(q->z - gCamera->f3C, 20000))
                        continue;
                } else {
                    if (!NEAR(q->x - gCamera->f34, 10000) || !NEAR(q->z - gCamera->f3C, 10000))
                        continue;
                }
                t = &D_800AC1B8[q->f1F];
                AddSprite3D(q->x, q->y >> 5, q->z, q->f16 * t->w / t->f6, q->f16 * t->h / t->f6, 0, ang, t->u, t->v,
                              t->w - 1, t->h - 1, 0x80, 0x80, 0x80, t->f4, t->f5, f, 0);
            }
        }
        if (j < 3) {
            j++;
            goto outer;
        }
    }
    if (D_800B0B60 != 0) {
        f = 0x60;
        if (gSplitScreen == 0) {
            f = 0x160;
            if (gEvent == 3)
                f = 0x60;
        }
        k = gPickups;
        for (i = 0; i < *D_800D1C94; i++, k++) {
            if (f & 0x100) {
                if (!NEAR(k->x - gCamera->f34, 20000) || !NEAR(k->z - gCamera->f3C, 20000))
                    continue;
            } else {
                if (!NEAR(k->x - gCamera->f34, 10000) || !NEAR(k->z - gCamera->f3C, 10000))
                    continue;
            }
            h = k->f16 * 2;
            AddSprite3D(k->x, k->y >> 5, k->z, h, h, 0, (short)gCamera->f54, 0xC0, 0x80, 0x37, 0x37, 0x80, 0x80, 0x80,
                          0x15, 0xB, f, 0);
        }
    }
    if (D_800B07E6 != 0 && gNumRacers >= 2 && (D_800C3A42 & 0x40) && D_800B0EBC != 0 && D_800B0B98 != 0) {
        pi = &D_800D1C78->e[D_800B0EBC].x;
        for (i = 0; i < D_800B0B98; i++, pi += 3) {
            if (!NEAR(pi[0] - gCamera->f34, 20000) || !NEAR(pi[2] - gCamera->f3C, 20000))
                continue;
            AddGlow3D(pi[0], pi[1], pi[2], 0x80, 0, 0, 0, 0x80, 0);
        }
    }
    if (D_800B0E00 != 0 && gCourse == 0x16) {
        for (i = 0; i < D_800B0E00 * 3; i++) {
            x = D_800D15A0[i].f10 >> 5;
            z = D_800D15A0[i].f18 >> 5;
            if (!NEAR(x - gCamera->f34, 10000) || !NEAR(z - gCamera->f3C, 10000))
                continue;
            y = D_800D15A0[i].f14 >> 5;
            if (D_800D15A0[i].f27 == -1)
                AddSprite3D(x, y, z, 0x40, 0x40, 0, 0, 0xA0, 0xE0, 0x1F, 0x1F, 0x70, 0x70, 0x70, 0x15, 0xE, 0x120, 0);
            DrawLine3D(x, y, z, 0, 0, 0, D_800D15A0[i].f0 >> 5, (D_800D15A0[i].f4 >> 5) - 0x400,
                          D_800D15A0[i].f8 >> 5, 0xFF, 0xFF, 0xFF, 0x20);
        }
    }
    if (D_800B0ACA != 0) {
        fx = gWeatherDrops;
        for (i = 0; i < 16; i++, fx++) {
            if (fx->f14 == -1)
                continue;
            x = fx->x >> 5;
            z = fx->z >> 5;
            if (!NEAR(x - gCamera->f34, 20000) || !NEAR(z - gCamera->f3C, 20000))
                continue;
            y = fx->y >> 5;
            if (fx->f1C == 1)
                DrawLine3D(x, y, z, fx->f23, fx->f24, fx->f25, x, (fx->y - fx->f10 * 2) >> 5, z, 0, 0, 0, 0x20);
            else
                AddSprite3D(x, y, z, fx->f1A, fx->f1B, 0, 0, fx->f1E, fx->f1F, fx->f20, fx->f21, fx->f23, fx->f24,
                              fx->f25, fx->f22, fx->f29, (short)(fx->f18 | 0x100), 0);
        }
    }
    if (D_800B0C68 != 0) {
        pi = &D_800D1C7C->e[0].x;
        for (i = 0; i < D_800B0C68; i++, pi += 6) {
            if (!NEAR(pi[0] - gCamera->f34, 20000) || !NEAR(pi[2] - gCamera->f3C, 20000))
                continue;
            AddGlow3D(pi[0], pi[1], pi[2], 0, 0, 0x80, 0x80, 0x80, 0);
        }
    }
    if (D_800B0DC6 != 0) {
        pi = &D_800D1C9C->e[0].x;
        for (i = 0; i < D_800B0DC6; i++, pi += 9) {
            if (!NEAR(pi[0] - gCamera->f34, 20000) || !NEAR(pi[2] - gCamera->f3C, 20000))
                continue;
            AddGlow3D(pi[0], pi[1], pi[2], 0, 0, 0x80, 0x80, 0x80, 0);
        }
    }
    if (gMode == 0x14) {
        x = gChicken >> 5;
        z = D_800CB660 >> 5;
        if (NEAR(x - gCamera->f34, 20000) && NEAR(z - gCamera->f3C, 20000))
            AddAngledSprite3D(x, D_800CB65C >> 5, z, gSinTable[D_800CB678], gCosTable[D_800CB678], -1);
    }
}
