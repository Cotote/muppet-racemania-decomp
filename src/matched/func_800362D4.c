#include "common.h"
/* AddGlow3D - queues two camera-relative 3D sprites at the same spot (texture 21, 256x256), the
 * second turned a further 0x200, each with its own colour. Both spin with the frame counter. */
typedef struct { char pad0[0x384]; int cx, cy, cz; } Scratch;
#define SCRATCH ((Scratch *)0x1F800000)
typedef struct { int xy, z, size, rot, tpage, tex, code; } Sprite;
typedef struct { short tpage; short clut; char pad[12]; } TexInfo;
typedef struct { u8 pad[0x54]; u16 ang; } View;
void func_80011E3C(Sprite *, int);
int gNumSprites3D;
extern int gFrameCount;
extern View *gCamera;
extern Sprite gSprites3D[];
extern TexInfo gTextures[];

static inline void AddSprite(int x, int y, int z, short size, short rot, u8 r, u8 g, u8 b) {
    int rx = x - SCRATCH->cx;
    int ry = y - SCRATCH->cy;
    int rz = z - SCRATCH->cz;
    int unused[4];

    if ((unsigned int)(ry + 20000) > 40000)
        return;
    gSprites3D[gNumSprites3D].xy = (rx & 0xFFFF) + (ry << 16);
    gSprites3D[gNumSprites3D].z = rz & 0xFFFF;
    gSprites3D[gNumSprites3D].size = size + (size << 16);
    gSprites3D[gNumSprites3D].rot = rot << 16;
    gSprites3D[gNumSprites3D].tpage = ((gTextures[21].tpage + 0x20) & 0xFFFF) + (gTextures[21].clut << 16);
    gSprites3D[gNumSprites3D].tex = 0x3F3F0000;
    gSprites3D[gNumSprites3D].code = r + (g << 8) + (b << 16) + 0x2E000000;
    if (++gNumSprites3D >= 64) {
        func_80011E3C(gSprites3D, gNumSprites3D);
        gNumSprites3D = 0;
    }
}

void AddGlow3D(int x, int y, int z, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2) {
    short rot;
    short size;

    size = 0x100;
    rot = (gFrameCount & 0x7F) << 5;
    rot = (gCamera->ang - rot) & 0xFFF;
    AddSprite(x, y, z, size, rot, r1, g1, b1);
    AddSprite(x, y, z, size, (rot + 0x200) & 0xFFF, r2, g2, b2);
}
