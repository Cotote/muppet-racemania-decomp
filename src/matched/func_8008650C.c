#include "common.h"
/* UpdateWeather - rain/snow drops: spawns one drop per frame above a random camera point and moves/fades
 * the 16 drops (gWeatherDrops); a finished drop makes a splash (rain) or puff and a sound. */
typedef struct {
    int x, y, z;            /* 0x00 */
    int floor;              /* 0x0C */
    int vel;                /* 0x10 */
    short t, dur;           /* 0x14 */
    u8 pad18[2];
    u8 f1A, f1B;            /* 0x1A */
    u8 pad1C;
    u8 f1D;                 /* 0x1D */
    u8 pad1E[5];
    u8 r, g, b;             /* 0x23 */
    u8 r0, g0, b0;          /* 0x26 */
    u8 pad29[3];
} Drop;
typedef struct { u16 flags; u8 pad[10]; } CourseInfo;
typedef struct { u8 pad0[0x20]; short f20; u8 pad22[2]; short f24; u8 pad26[2]; int f28; u8 pad2C[4]; int f30; u8 pad34[0x70 - 0x34]; } Obj70;

extern u8 D_800B0ACA, D_800B0ECC;
extern int gCourse;
extern CourseInfo D_800ACB3A[];
extern Drop gWeatherDrops[];
extern Obj70 gCameras[];
extern short gNumCameras;
extern int D_800B0B78;
extern short D_800B0AE4;
extern int D_800B0C00, D_800B0A54;
extern s8 *gRandomBytes;
extern int gTicks;
extern s8 D_800B0E38;
extern int rand(void);
extern void QueryGround(int, int, int);
extern void SpawnFlash(int, int, int, int, int);
extern void SpawnParticle(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
extern void PlaySoundAt(int, int, int, int, int, int, int);

void UpdateWeather(void) {
    Drop *e;
    Obj70 *o;
    short wide;
    int x, z, v;
    short i, k, kk, snd;
    int r, g;
    int m, c, y;

    if (D_800B0ACA != 0) {
    wide = D_800ACB3A[gCourse].flags & 0x20;
    e = &gWeatherDrops[D_800B0ECC];
    if (e->t == -1) {
        o = &gCameras[(D_800B0ECC & 1) % gNumCameras];
        c = -0x17FFD;
        m = 1000;
        x = o->f28 + c + rand() * 6 + ((o->f20 * m) >> 5);
        z = o->f30 + c + rand() * 6 + ((o->f24 * m) >> 5);
        QueryGround(x, D_800B0B78 << 5, z);
        if (D_800B0AE4 != 0) {
            y = D_800B0C00;
            e->f1D = y == D_800B0A54;
            e->x = x;
            e->z = z;
            e->floor = y;
            e->t = e->dur = *gRandomBytes++ / 4 + 0x40;
            e->f1B = e->f1A = 0x60;
            if (wide) {
                e->vel = rand() / 64 + 0x400;
                e->y = D_800B0C00 - e->vel * 3 * e->dur / 4;
                e->r0 = e->g0 = e->b0 = 0x80;
            } else {
                e->vel = rand() / 16 + 0x800;
                e->y = D_800B0C00 - e->vel * e->dur;
                e->r0 = 0;
                e->g0 = e->b0 = 0xFF;
            }
            D_800B0ECC++;
            if (D_800B0ECC == 16) D_800B0ECC = 0;
        }
    }
    e = gWeatherDrops;
    for (i = 0; i < 16; i++, e++) {
        if (e->t == -1) continue;
        e->t -= gTicks;
        if (e->t >= 0) {
            e->y += e->vel * gTicks;
            if (wide && e->floor < e->y) {
                e->y = e->floor;
                if (D_800B0E38 < 7) {
                    e->f1A = 0x80;
                    e->f1B = 0x40;
                }
            }
            m = e->dur / 4;
            if (wide && e->t < m) {
                e->r = e->r0 * e->t / m;
                e->g = e->g0 * e->t / m;
                e->b = e->b0 * e->t / m;
            } else if (e->t >= e->dur - m) {
                kk = e->dur - (short)(e->t + 1);
                k = kk;
                e->r = e->r0 * k / m;
                e->g = e->g0 * k / m;
                e->b = e->b0 * k / m;
            } else {
                e->r = e->r0;
                e->g = e->g0;
                e->b = e->b0;
            }
        } else {
            e->t = -1;
            if (!wide) {
                if (e->f1D) {
                    SpawnFlash(e->x, e->floor, e->z, 0, 0xC0);
                    snd = 0x1F;
                } else {
                    SpawnParticle(e->x, e->floor, e->z, 0, 0, 0, 0, 0, 0, 0x10, 0, 0x80, 0x80, 0x60, 0x60, 0x10);
                    snd = -1;
                }
                if (snd != -1) PlaySoundAt(snd, 0x157C, 0x40, e->x, e->floor, e->z, -1);
            }
        }
    }
    }
}
