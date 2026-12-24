#include "names.h"
/* AddAngledSprite3D - queues one camera-facing scenery sprite: picks one of 14 angle frames from the
 * direction (dx, dz) relative to the camera yaw, adds a wobble to the roll unless wobble == -1, and
 * writes the sprite (same layout and order as AddSprite3D). The texture page comes from the
 * texture table entry gTextures[20]; reading it as an array element keeps its loads after the
 * sprite stores, like the original. */
typedef struct { char pad0[0x384]; int cx, cy, cz; } Scratch;
#define SCRATCH ((Scratch *)0x1F800000)
typedef struct { int xy, z, size, rot, uv, tex, code; } Sprite;
typedef struct { unsigned short u, v, clut; } Frame;
typedef struct { char pad0[0x52]; unsigned short yaw; unsigned short roll; } View;
int ratan2(int, int);
void func_80011E3C(Sprite *, int);
extern Frame D_800A8848[];
extern short gSinTable[];
int gNumSprites3D;
extern int gFrameCount;
extern View *gCamera;
extern Sprite gSprites3D[];
typedef struct { short tpage; short clut; char pad[12]; } TexInfo;
extern TexInfo gTextures[];

void AddAngledSprite3D(int x, int y, int z, short dx, short dz, short wobble) {
    short a;
    Frame *f;
    unsigned short rot;
    short s;
    int rx, ry, rz;
    unsigned short u, v, clut;
    int unused[4]; /* unused local in the original: it only reserves stack */

    a = (ratan2(dx, dz) & 0xFFF) - gCamera->yaw;
    if (a > 0x800) {
        a -= 0x1000;
    } else if (a < -0x800) {
        a += 0x1000;
    }
    a = (a + 0x92) & 0xFFF;
    a /= 293;
    f = &D_800A8848[a];
    if (wobble == -1) {
        rot = gCamera->roll;
    } else {
        s = gSinTable[(((gFrameCount & 0xF) << 8) + (wobble << 9)) & 0xFFF];
        rot = (gCamera->roll + s / 128) & 0xFFF;
    }
    u = f->u;
    v = f->v;
    clut = f->clut;
    rx = x - SCRATCH->cx;
    ry = y - SCRATCH->cy;
    rz = z - SCRATCH->cz;
    if ((unsigned int)(ry + 20000) <= 40000) {
        gSprites3D[gNumSprites3D].xy = (rx & 0xFFFF) + (ry << 16);
        gSprites3D[gNumSprites3D].z = rz & 0xFFFF;
        gSprites3D[gNumSprites3D].size = 0xC000C0;
        gSprites3D[gNumSprites3D].rot = rot << 16;
        gSprites3D[gNumSprites3D].uv = ((gTextures[20].tpage + 0x60) & 0xFFFF) + ((gTextures[20].clut + 7) << 16);
        gSprites3D[gNumSprites3D].tex = (short)u + ((v << 16) >> 8) + (clut << 16) + 0x1F000000;
        gSprites3D[gNumSprites3D].code = 0x2C808080;
        if (++gNumSprites3D >= 64) {
            func_80011E3C(gSprites3D, gNumSprites3D);
            gNumSprites3D = 0;
        }
    }
}
