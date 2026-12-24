#include "common.h"
/* FindTrackEdge - finds the track edge (section 10) or floor triangle (section 25) nearest the racer and stores its index/height. */
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; short pad; P3 e[1]; } P3Tbl;
typedef struct {
    int x, y, z;            /* 0x000 */
    u8 pad0C[0x338 - 0xC];
    int f338;               /* 0x338 */
    u8 pad33C[0x39C - 0x33C];
    int f39C;               /* 0x39C */
    u8 pad3A0[0x4C2 - 0x3A0];
    s8 f4C2;                /* 0x4C2 */
    u8 pad4C3[0x4F8 - 0x4C3];
    s8 f4F8;                /* 0x4F8 */
} Racer;
extern P3Tbl *gLevelSections[];
int abs(int);
#define Abs abs
extern int IsLeftOfLine(int, int, int, int, int, int);

void FindTrackEdge(Racer *r) {
    P3Tbl *tbl;
    P3 *p;
    short n, cnt, rem;
    short i;
    int best, d;
    int px, pz, h;
    int x0, x1, z0, z1;
    r->f4F8 = -1;
    if (gLevelSections[10] != 0) {
        n = gLevelSections[10]->n;
        cnt = n / 3;
        rem = best = n % 3;
        if (rem == 0 && cnt != 0) {
            p = gLevelSections[10]->e;
            best = 0x7FFFFFFF;
            px = r->x >> 5;
            pz = r->z >> 5;
            h = r->f338 >> 5;
            for (i = 0; i < cnt; i++, p += 3) {
                if ((p[0].y + p[1].y) / 2 < h)
                    continue;
                if (h < p[2].y)
                    continue;
                x1 = p[1].x;
                x0 = p[0].x;
                z1 = p[1].z;
                z0 = p[0].z;
                if (Abs(x1 - x0) < Abs(z1 - z0)) {
                    d = Abs(px - x0);
                    if (d > 0x1000 || d > best)
                        continue;
                    if (z0 < z1) {
                        if (pz < z0 || z1 < pz)
                            continue;
                    } else {
                        if (pz < z1 || z0 < pz)
                            continue;
                    }
                    best = d;
                    r->f4F8 = i;
                    r->f39C = p[0].x << 5;
                    r->f4C2 = 2;
                } else {
                    d = Abs(pz - z0);
                    if (d > 0x1000 || d > best)
                        continue;
                    if (x0 < x1) {
                        if (px < x0 || x1 < px)
                            continue;
                    } else {
                        if (px < x1 || x0 < px)
                            continue;
                    }
                    r->f4F8 = i;
                    best = d;
                    r->f39C = p[0].z << 5;
                    r->f4C2 = 0;
                }
            }
            if (r->f4F8 != -1)
                return;
        }
    }
    tbl = gLevelSections[25];
    if (tbl != 0) {
        n = gLevelSections[25]->n;
        cnt = n / 3;
        rem = n % 3;
        if (rem == 0 && cnt != 0) {
            p = tbl->e;
            best = 0x7FFFFFFF;
            px = r->x >> 10;
            pz = r->z >> 10;
            for (i = 0; i < cnt; i++, p += 3) {
                h = (p[0].y + p[1].y + p[2].y) / 3;
                d = Abs(h - (r->y >> 5));
                if (d > 0x1000 || d > best)
                    continue;
                if (IsLeftOfLine(px, pz, p[0].x >> 5, p[0].z >> 5, p[1].x >> 5, p[1].z >> 5) &&
                    IsLeftOfLine(px, pz, p[1].x >> 5, p[1].z >> 5, p[2].x >> 5, p[2].z >> 5) &&
                    IsLeftOfLine(px, pz, p[2].x >> 5, p[2].z >> 5, p[0].x >> 5, p[0].z >> 5)) {
                    best = d;
                    r->f39C = h << 5;
                    r->f4F8 = i;
                    r->f4C2 = 1;
                }
            }
        }
    }
}
