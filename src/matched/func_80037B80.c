#include "common.h"
/* verify-rodata: 0x80020F64 */
/* DrawRacerEffects - per-racer 3D effects: for every racer near the camera (x/z within 20000 of the view),
 * runs the effect for its current kind: four kinds have their own functions, the rest push one
 * camera-facing sprite into the sprite batch (flushed through func_80011E3C every 64 sprites).
 * PutSprite is an inline whose byte parameters (texture u/v/w/h, colour r/g/b/code) fold into the two
 * packed constants; the identical tails of the inlined copies are cross-jumped by GCC. */
typedef struct { char pad0[0x384]; int cx, cy, cz; } Scratch;
#define SCRATCH ((Scratch *)0x1F800000)
typedef struct { int xy, z, size, rot, uv, tex, code; } Sprite;
typedef struct { short tpage; short clut; char pad[12]; } TexInfo;
typedef struct { char pad0[0x34]; int x; char pad38[4]; int z; char pad40[0x14]; u16 ang; } View;
typedef struct {
    int x, y, z;
    char pad0C[0x300 - 0xC];
    int f300, f304, f308, f30C, f310;
    char pad314[0x330 - 0x314];
    int f330;
    char pad334[4];
    int f338;
    char pad33C[4];
    int f340;
    char pad344[0x4D7 - 0x344];
    s8 f4D7;
    char pad4D8[0x4F1 - 0x4D8];
    s8 kind;
    char pad4F2[0x504 - 0x4F2];
} Racer;

void func_80011E3C(Sprite *, int);
void DrawRacerBox(Racer *);
void DrawRacerSheet(Racer *);
void DrawRacerGlow(Racer *);
void DrawRacerFlame(Racer *);
void DrawExhaustFlames(Racer *);

int gNumSprites3D;
extern short gSinTable[];
extern short gNumExtraRacers;
extern int gFrameCount;
extern short gNumRacers;
extern View *gCamera;
extern Racer gRacers[];
extern Sprite gSprites3D[];
extern TexInfo gTextures[];

static inline void PutSprite(int x, int y, int z, short zoff, short w, short h, short rot, short flags, u8 u, u8 v,
                             u8 tw, u8 th, u8 r, u8 g, u8 b, u8 cmd, TexInfo *t, short du, short dv) {
    int rx = x - SCRATCH->cx;
    int ry = y - SCRATCH->cy;
    int rz = z - SCRATCH->cz;
    int unused[4];
    int tp, cl;

    if ((u32)(ry + 20000) > 40000)
        return;
    gSprites3D[gNumSprites3D].xy = (rx & 0xFFFF) + (ry << 16);
    gSprites3D[gNumSprites3D].z = (rz & 0xFFFF) + (zoff << 16);
    gSprites3D[gNumSprites3D].size = (w & 0xFFFF) + (h << 16);
    gSprites3D[gNumSprites3D].rot = (rot << 16) + flags;
    tp = t->tpage;
    cl = t->clut;
    gSprites3D[gNumSprites3D].tex = u + (v << 8) + (tw << 16) + (th << 24);
    gSprites3D[gNumSprites3D].code = r + (g << 8) + (b << 16) + (cmd << 24);
    gNumSprites3D++;
    gSprites3D[gNumSprites3D - 1].uv = ((tp + du) & 0xFFFF) + ((cl + dv) << 16);
    if (gNumSprites3D >= 64) {
        func_80011E3C(gSprites3D, gNumSprites3D);
        gNumSprites3D = 0;
    }
}

#define SIN(p) (gSinTable[(((gFrameCount & 0x3F) << 6) + ((p)->f4D7 << 8)) & 0xFFF] / 64)

void DrawRacerEffects(void) {
    Racer *p;
    short i;
    int a, s;

    p = gRacers;
    for (i = 0; i < gNumRacers + gNumExtraRacers; i++, p++) {
        if ((u32)((p->f330 >> 5) - gCamera->x + 20000) > 40000)
            continue;
        if ((u32)((p->f340 >> 5) - gCamera->z + 20000) > 40000)
            continue;
        switch (p->kind) {
        case 11:
            DrawRacerBox(p);
            break;
        case 0:
            DrawRacerSheet(p);
            break;
        case 14:
            DrawRacerGlow(p);
            break;
        case 21:
            DrawRacerFlame(p);
            break;
        case 16:
            PutSprite(p->f330 >> 5, p->f338 >> 5, p->f340 >> 5, -0x60, p->f304, p->f304, 0, 0,
                      0x0, 0x40, 0x1F, 0x1F, 0x0, 0x60, 0xC0, 0x2E, &gTextures[21], 0x20, 4);
            break;
        case 15:
            a = p->f30C;
            PutSprite(p->f300 >> 5, p->f304 >> 5, p->f308 >> 5, -0x20, a, a * 160 / 128, p->f310, 4,
                      0x80, 0x80, 0x1F, 0x27, a, a, a, 0x2C, &gTextures[20], 0x60, 0xA);
            break;
        case 19:
            PutSprite(p->x >> 5, p->y >> 5, p->z >> 5, -0x20, p->f300 * 4, p->f300 * 4,
                      (SIN(p) + gCamera->ang) & 0xFFF, 4, 0xA0, 0x80, 0x1F, 0x27, 0x80, 0x80, 0x80, 0x2C, &gTextures[20], 0x60, 0xA);
            break;
        case 4:
            PutSprite(p->x >> 5, p->y >> 5, p->z >> 5, -0x20, p->f300 * 6, p->f300 * 6,
                      gCamera->ang, 4, 0xA0, 0x10, 0x17, 0x17, 0x80, 0x80, 0x80, 0x2C, &gTextures[21], 0x60, 0xB);
            break;
        case 20:
            PutSprite(p->x >> 5, p->y >> 5, p->z >> 5, -0x20, p->f300 * 27 / 8, p->f300 * 7,
                      (SIN(p) + gCamera->ang) & 0xFFF, 4, 0xC0, 0x40, 0x1A, 0x37, 0x80, 0x80, 0x80, 0x2C, &gTextures[15], 0x60, 7);
            break;
        case 23:
            PutSprite(p->x >> 5, p->y >> 5, p->z >> 5, -0x20, p->f300 * 8, p->f300 * 11,
                      (SIN(p) + gCamera->ang) & 0xFFF, 4, 0x20, 0xC0, 0x1F, 0x2B, 0x80, 0x80, 0x80, 0x2C, &gTextures[21], 0x60, 0xB);
            break;
        case 12:
            DrawExhaustFlames(p);
            break;
        }
    }
}
