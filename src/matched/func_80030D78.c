#include "common.h"
/* DrawMarkers - draws the four floating pickups/markers as camera-facing sprites: skips inactive or
 * far-away ones, then queues a sprite (spinning bob for flag 0x40, plain ones for flag 1, else the
 * scenery sprite routine AddAngledSprite3D for flag 0x400, else a large one), flushing the batch at 64.
 * The texture pages D_800E0040/42/50/52 (tpage/clut of entries 20 and 21 of the gTextures table) are
 * declared as separate arrays: read as array elements their loads stay after the sprite stores, and
 * separate symbols stop GCC from keeping one table address in a register across the loop. */
/* DrawMarkers - draws the four floating pickups/markers as camera-facing sprites: skips inactive or
 * far-away ones, then queues a sprite (spinning bob for flag 0x40, plain ones for flag 1, else the
 * scenery sprite routine AddAngledSprite3D for flag 0x400, else a large one), flushing the batch at 64. */
typedef struct { char pad0[0x384]; int cx, cy, cz; } Scratch;
#define SCRATCH ((Scratch *)0x1F800000)
typedef struct { int xy, z, size, rot, uv, tex, code; } Sprite;
typedef struct { char pad0[0x34]; int x; int pad38; int z; char pad40[0x14]; u16 roll; } View;
typedef struct {
    int x, y, z;            /* 0x00 */
    short dx;               /* 0x0C */
    short pad0E[3];
    short dz;               /* 0x14 */
    u8 pad16[0x18];
    u8 active;              /* 0x2E */
    u8 pad2F[5];
    u16 flags;              /* 0x34 */
    u8 pad36[4];
    u16 rot;                /* 0x3A */
    u8 pad3C[0xC];
} Marker;                   /* 0x48 */
extern void AddAngledSprite3D(int, int, int, short, short, short);
extern void func_80011E3C(Sprite *, int);
extern short gSinTable[];
int gNumSprites3D;
extern int gFrameCount;
extern View *gCamera;
extern Marker gProjectiles[];
extern Sprite gSprites3D[];
extern short D_800E0040[], D_800E0042[], D_800E0050[], D_800E0052[];

/* PUT: one camera-relative sprite into the batch (same layout and order as AddSprite3D). */
#define PUT(SZ, ROT, ADD, TEX, U, V, DV) {                                              \
    u16 rot = ROT;                                                                      \
    int rx = x - SCRATCH->cx;                                                           \
    int ry = y - SCRATCH->cy;                                                           \
    int rz = z - SCRATCH->cz;                                                           \
    if ((u32)(ry + 20000) <= 40000) {                                                   \
        gSprites3D[gNumSprites3D].xy = (rx & 0xFFFF) + (ry << 16);                         \
        gSprites3D[gNumSprites3D].z = rz & 0xFFFF;                                         \
        gSprites3D[gNumSprites3D].size = SZ;                                               \
        gSprites3D[gNumSprites3D].rot = (rot << 16) + ADD;                                 \
        gSprites3D[gNumSprites3D].uv = ((U + 0x60) & 0xFFFF) + ((V + DV) << 16);           \
        gSprites3D[gNumSprites3D].tex = TEX;                                               \
        gSprites3D[gNumSprites3D].code = 0x2C808080;                                       \
        if (++gNumSprites3D >= 64) {                                                       \
            func_80011E3C(gSprites3D, gNumSprites3D);                                      \
            gNumSprites3D = 0;                                                             \
        }                                                                               \
    }                                                                                   \
}

void DrawMarkers(void) {
    Marker *o;
    short i;
    int x, y, z;
    short s;
    u16 r;
    int unused[4]; /* unused local in the original: it only reserves stack */

    o = gProjectiles;
    for (i = 0; i < 4; i++, o++) {
        if (o->active == 0)
            continue;
        x = o->x >> 5;
        z = o->z >> 5;
        if ((u32)(x - gCamera->x + 20000) > 40000)
            continue;
        if ((u32)(z - gCamera->z + 20000) > 40000)
            continue;
        y = o->y >> 5;
        if (o->flags & 0x40) {
            s = gSinTable[(((gFrameCount & 0xF) << 8) + (i << 9)) & 0xFFF];
            r = (gCamera->roll + s / 128) & 0xFFF;
            PUT(0xC00090, r, 4, 0x3D278240, D_800E0040[0], D_800E0042[0], 9);
        } else if (o->flags & 1) {
            PUT(0xC000C0, o->rot, 0, 0x29295640, D_800E0050[0], D_800E0052[0], 5);
        } else if (o->flags & 0x400) {
            AddAngledSprite3D(x, y, z, o->dx, o->dz, i);
        } else {
            PUT(0x1180064, o->rot, 0, 0x3713C0C0, D_800E0050[0], D_800E0052[0], 15);
        }
    }
}
