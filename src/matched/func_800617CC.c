#include "common.h"
/* UpdateAmbientSounds - ambient sound emitters (3 per group): phase/flag update, nearest-object check, camera-relative
 * follow point (smoothed), volume envelope and sound call. `n` doubles as object-loop counter, step count and volume.
 * The distance is worked out per axis as "minus the old point, plus the new one". GCC merges that into one subtraction, but
 * the extra step is what gives the original registers; `dx = c->x - c->cx` does not match. The exact wording is inferred. */
typedef struct {
    int x, y, z;        /* 0x00 */
    int pad0C;
    int cx, cy, cz;     /* 0x10 */
    int pad1C;
    int f20;            /* 0x20 */
    u16 phase;          /* 0x24 */
    u8 flag;            /* 0x26 */
    s8 target;          /* 0x27 */
    u16 f28;            /* 0x28 */
    u16 f2A;            /* 0x2A */
} Snd;
typedef struct { int x, y, z; u8 pad[0x70 - 0xC]; } Obj70;
typedef struct {
    u8 pad0[0x330];
    int f330;
    int pad334;
    int f338;
    int pad33C;
    int f340;
    u8 pad344[0x504 - 0x344];
} Racer;
extern Snd D_800D15A0[];
extern Racer gRacers[];
extern Obj70 D_800C4F68[];
extern void *gLevelSections[];
extern int gTicks, gCeilingY, gCeilingFace;
extern short gNumCameras;
extern u16 gAimYaw, gAimPitch;
s8 D_800B0E00;
extern void SamplePath(void *, short, short, int, Snd *, int);
extern void QueryGround(int, int, int);
extern void AddShadowQuad(int, int, int, int, int, int, int, int);
extern void AimAt(int, int, int);

void UpdateAmbientSounds(void) {
    Snd *c;
    short g, j;
    short n;
    int d, e;
    int x, y, z;
    int dx, dy, dz;
    u32 t;
    s8 tg;
    c = D_800D15A0;
    for (g = 0; g < D_800B0E00; g++) {
        for (j = 0; j < 3; j++) {
            t = c->phase + (gTicks << 5);
            c->phase = t;
            if ((t >> 15) & 1) {
                c->flag = 1;
                c->phase += 0x8000;
            } else {
                c->flag = 0;
            }
            SamplePath(gLevelSections[4], g * 32, g * 32 + 31, c->phase, c, 0);
            for (n = 0; n < gNumCameras; n++) {
                d = c->x - D_800C4F68[n].x;
                if (d >= -0x20000 && d < 0x20000)
                    goto found;
                e = c->z - D_800C4F68[n].z;
                if (e >= -0x20000 && e < 0x20000)
                    goto found;
            }
            gCeilingFace = 0;
            goto done;
        found:
            QueryGround(c->x, c->y, c->z);
            c->f20 = gCeilingY;
        done:
            if (c->flag) {
                c->cx = c->x;
                c->cy = c->y;
                c->cz = c->z;
            } else if ((tg = c->target) != -1) {
                c->cx = gRacers[tg].f330;
                c->cy = gRacers[tg].f338;
                c->cz = gRacers[tg].f340;
            } else {
                n = gTicks;
                x = c->x;
                dx = -c->cx;
                dx += x;
                y = c->y;
                dy = -c->cy;
                dy += y;
                z = c->z;
                dz = -c->cz;
                dz += z;
                do {
                    dx = dx * 7 / 8;
                    dy = dy * 7 / 8;
                    dz = dz * 7 / 8;
                    c->cx = c->x + dx;
                    c->cy = c->y + dy;
                    c->cz = c->z + dz;
                } while (--n > 0);
            }
            if (gCeilingFace != 0) {
                n = c->phase >> 4;
                if (c->phase >= 0x800) {
                    n = 0x80;
                    if (c->phase >= 0x7800)
                        n = (0x7FFF - c->phase) / 16;
                }
                AddShadowQuad(c->x, c->f20, c->z, gCeilingFace, 10, 0x80, n, 0);
            }
            AimAt((c->x - c->cx) >> 5, (c->y - 0x8000 - c->cy) >> 5, (c->z - c->cz) >> 5);
            c->f28 = gAimYaw;
            c->f2A = gAimPitch;
            c++;
        }
    }
}
