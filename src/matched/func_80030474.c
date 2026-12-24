#include "common.h"
typedef struct { char pad0[0x384]; int cx, cy, cz; } Scratch;
#define SCRATCH ((Scratch *)0x1F800000)
typedef struct { int xy, z, size, rot, tpage, tex, code; } Sprite;
typedef struct { short tpage; short clut; char pad[12]; } TexInfo;
void func_80011E3C(Sprite *, int);
int gNumSprites3D;
extern Sprite gSprites3D[];
extern TexInfo gTextures[];

/* queues a camera-relative 3D sprite for the batch renderer */
void AddSprite3D(int x, int y, int z, u16 w, u16 h, u16 rot, u16 rot2, u16 u, u16 v, u16 tw, u16 th,
                   unsigned char r, unsigned char g, unsigned char b, u16 tex, u16 clut, u16 flags, u16 zofs) {
    int rx = x - SCRATCH->cx;
    int ry = y - SCRATCH->cy;
    int rz = z - SCRATCH->cz;
    int abr;
    int unused[4]; /* unused local in the original: it only reserves stack */

    if (flags & 0x100) {
        if ((unsigned int)(ry + 20000) > 40000) {
            return;
        }
    } else if ((unsigned int)(ry + 10000) > 20000) {
        return;
    }
    gSprites3D[gNumSprites3D].xy = (rx & 0xFFFF) + (ry << 16);
    gSprites3D[gNumSprites3D].z = (rz & 0xFFFF) + (zofs << 16);
    gSprites3D[gNumSprites3D].size = (w & 0xFFFF) + (h << 16);
    gSprites3D[gNumSprites3D].rot = rot + (rot2 << 16);
    abr = flags & 0x60;
    gSprites3D[gNumSprites3D].tpage = ((gTextures[(short)tex].tpage + abr) & 0xFFFF) + ((gTextures[(short)tex].clut + (short)clut) << 16);
    gSprites3D[gNumSprites3D].tex = (short)u + ((v << 16) >> 8) + (tw << 16) + (th << 24);
    if (abr == 0x60) {
        gSprites3D[gNumSprites3D].code = r + (g << 8) + (b << 16) + 0x2C000000;
    } else {
        gSprites3D[gNumSprites3D].code = r + (g << 8) + (b << 16) + 0x2E000000;
    }
    if (++gNumSprites3D >= 64) {
        func_80011E3C(gSprites3D, gNumSprites3D);
        gNumSprites3D = 0;
    }
}
