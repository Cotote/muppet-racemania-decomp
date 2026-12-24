#include "common.h"
/* UpdateWarp - "warp" sequence (sibling of UpdateLaunchPad): when the racer touches a warp in track
 * section 15 (pairs of points; the partner of point i is i ^ 1) or section 23 (3 points each), it is
 * pulled onto the entry point (t 0..60), carried to the exit point with a little random wobble
 * (60..180, plus a sideways offset on track 12), then held at the exit with growing scale (180..240). */
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; u16 pad; P3 pts[1]; } CPList;
typedef struct {
    int x, y, z;
    short f0C, dir, f10;    /* 0x00C */
    u8 pad12[0x2D6 - 0x12];
    short f2D6, f2D8, f2DA; /* 0x2D6 */
    u8 pad2DC[0x2F4 - 0x2DC];
    int vx, vy, vz;         /* 0x2F4 */
    u8 pad300[0x442 - 0x300];
    short scale;            /* 0x442 */
    u8 pad444[0x4B3 - 0x444];
    u8 f4B3;                /* 0x4B3 */
    u8 pad4B4;
    u8 t;                   /* 0x4B5 */
    u8 pad4B6[0x4DD - 0x4B6];
    u8 f4DD;                /* 0x4DD */
    u8 pad4DE[0x4E6 - 0x4DE];
    s8 warp;                /* 0x4E6 */
    u8 pad4E7[0x4EF - 0x4E7];
    s8 kind;                /* 0x4EF */
    u8 pad4F0;
    s8 f4F1;                /* 0x4F1 */
} Racer;
extern CPList *gLevelSections[];
extern u8 D_800B0C68;
extern u8 D_800B0DC6;
extern int gCourse;
extern short gSinTable[];
extern short *gCosTable;
extern s8 *gRandomBytes;
extern int gTicks;
int abs(int);
extern int ratan2(int, int);
extern void PlaySoundAt(short, short, short, int, int, int, short);


void UpdateWarp(Racer *r) {
    int x10;
    int px;
    int tz;
    int dz;
    short i;
    int z10;
    int dx;
    int dy;
    short old;
    int py;
    int ty;
    short t;
    int pz;
    P3 *q;
    int tx;
    int y10;
    P3 *p;
    int d; short f;

    if (r->f4F1 != -1)
        return;
    tx = r->x >> 5;
    ty = r->y >> 5;
    tz = r->z >> 5;
    if (D_800B0C68 != 0) {
        if (r->warp == -1) {
            x10 = tx >> 5;
            y10 = ty >> 5;
            z10 = tz >> 5;
            p = gLevelSections[15]->pts;
            for (i = 0; i < D_800B0C68; i++, p += 2) {
                dx = (p->x >> 5) - x10;
                dy = (p->y >> 5) - y10;
                dz = (p->z >> 5) - z10;
                if (dx * dx + dy * dy + dz * dz < 0x100) {
                    r->warp = (i & ~1) + ((i + 1) & 1);
                    r->t = 0;
                    r->kind = 2;
                    r->f4DD |= 8;
                    goto pair;
                }
            }
        } else if (r->kind == 2) {
            goto pair;
        } else if (r->kind == 1) {
            goto tri;
        }
        if (r->warp != -1) {
        pair:
            q = &gLevelSections[15]->pts[r->warp * 2];
            if (r->warp & 1)
                p = q - 2;
            else
                p = q + 2;
            goto go;
        }
    }
    if (D_800B0DC6 == 0)
        return;
    if (r->warp == -1) {
        x10 = tx >> 5;
        p = gLevelSections[23]->pts;
        y10 = ty >> 5;
        z10 = tz >> 5;
        for (i = 0; i < D_800B0DC6; i++, p += 3) {
            dx = (p->x >> 5) - x10;
            dy = (p->y >> 5) - y10;
            dz = (p->z >> 5) - z10;
            if (dx * dx + dy * dy + dz * dz < 0x100) {
                r->f4DD |= 8;
                r->warp = i;
                r->t = 0;
                r->kind = 1;
                goto tri;
            }
        }
    } else if (r->kind == 2) {
        goto pair;
    } else if (r->kind == 1) {
        goto tri;
    }
    if (r->warp == -1)
        return;
tri:
    p = &gLevelSections[23]->pts[r->warp * 3];
    q = p + 1;
go:
    old = r->t;
    if (r->t == 0)
        PlaySoundAt(0x1E, 0x1600, 0x60, r->x, r->y, r->z, -1);
    px = (q->x << 5) + *gRandomBytes++ * 2;
    py = (q->y << 5) + *gRandomBytes++ * 2;
    pz = (q->z << 5) + *gRandomBytes++ * 2;
    if (gCourse == 12) {
        f = ratan2(q[1].x - q->x, q[1].z - q->z) & 0xFFF;
        px += gSinTable[f] * 3 / 2;
        pz += gCosTable[f] * 3 / 2;
    }
    t = r->t;
    if ((u8)t < 60) {
        i = abs((u8)t - 60);
        tx = p->x << 5;
        ty = p->y << 5;
        tz = p->z << 5;
        if (i < 0)
            i = 0;
        else if (i > 60)
            i = 60;
        r->scale = (i << 12) / 60;
    } else if ((unsigned)(t - 60) < 120) {
        f = t - 60;
        d = 120;
        tx = (p->x << 5) + (px - (p->x << 5)) * f / d;
        ty = (p->y << 5) + (py - (p->y << 5)) * f / d;
        tz = (p->z << 5) + (pz - (p->z << 5)) * f / d;
        r->scale = 0;
        r->dir = ratan2(q[1].x - q->x, q[1].z - q->z) & 0xFFF;
        r->f2D6 = 0;
        r->f2D8 = -0x1000;
        r->f2DA = 0;
        r->f0C = 0;
        r->f10 = 0;
    } else if ((u8)(t - 180) < 60) {
        tx = px;
        ty = py;
        tz = pz;
        i = r->t + (u16)-180;
        if (i < 0)
            i = 0;
        else if (i > 60)
            i = 60;
        r->scale = (i << 12) / 60;
    } else {
        r->scale = 0x1000;
    }
    if (r->t < 240) {
        i = gTicks;
        do {
            r->x += (tx - r->x) / 16;
            r->y += (ty - r->y) / 16;
            r->z += (tz - r->z) / 16;
        } while (--i > 0);
        r->vx = 0;
        r->vy = 0;
        r->vz = 0;
        r->t += gTicks;
        if (r->t >= 240)
            r->t = 240;
        r->f4B3 = 0;
        if (old < 180 && r->t >= 180)
            PlaySoundAt(0x1E, 0x1600, 0x60, r->x, r->y, r->z, -1);
    } else {
        r->f4B3 = 1;
    }
    if (r->f4B3 != 0) {
        if (r->kind == 2) {
            dx = (q->x >> 5) - (r->x >> 10);
            dy = (q->y >> 5) - (r->y >> 10);
            dz = (q->z >> 5) - (r->z >> 10);
            if (dx * dx + dy * dy + dz * dz < 0x100)
                return;
        }
        r->warp = -1;
        r->f4B3 = 0;
        r->kind = 0;
    }
}
