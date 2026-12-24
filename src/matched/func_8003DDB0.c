#include "common.h"
/* QueryGround - ground query at (x, y, z): looks up the collision grid cell, tests every face in it and records
 * the nearest floor (gGroundY/B0C), nearest wall-type face (C9C/C84), the nearest face above (B04/AE0) and
 * the lowest type-3 face (A54/F8C); D_800B0C00 gets the best height overall. */
typedef struct { int x, y, z; } V3;
typedef struct { u16 v[4]; u8 pad8[6]; u8 flags; u8 type; } Face;
int D_800B0B7C, D_800B0D38, D_800B0C00, gGroundY, D_800B0A54;
Face *D_800B0C84, *gGroundFace, *gCeilingFace, *D_800B0F8C;
short D_800B0AE4;
int D_800B0D64, D_800B0D6C;
int D_800B0B6C, D_800B0BB4, D_800B0B80, D_800B0BBC, D_800B0D78, D_800B0D7C;
u8 *D_800B0FB0;
u16 *D_800B0F40;
char *D_800B0E34, *D_800B0FA4, *D_800B0F90;
int D_800B0C9C, gCeilingY;
extern int GetTriangleHeight(int, int, V3 *, V3 *, V3 *);
int abs(int);

static inline short Side(int x, int z, V3 *p, V3 *q) {
    int px = p->x, pz = p->z;
    if ((x - px) * (q->z - pz) + (z - pz) * (px - q->x) < 0)
        return 0;
    return 1;
}

void QueryGround(int x, int y, int z) {
    int cx, cz, i, n, h;
    unsigned d, bestW, bestF, bestU;
    u16 *list;
    unsigned fl;
    Face *f;
    V3 *a, *b, *c, *e;

    x >>= 5;
    D_800B0C84 = 0;
    gGroundFace = 0;
    gCeilingFace = 0;
    D_800B0F8C = 0;
    D_800B0AE4 = 0;
    gGroundY = D_800B0C00 = D_800B0B7C << 5;
    D_800B0A54 = D_800B0D38 << 5;
    if (x < D_800B0B6C)
        cx = -1;
    else
        cx = (x - D_800B0B6C) / D_800B0BB4;
    D_800B0D64 = cx;
    if ((z >>= 5) < D_800B0B80)
        cz = -1;
    else
        cz = (z - D_800B0B80) / D_800B0BBC;
    D_800B0D6C = cz;
    if (cx >= 0 && cx < D_800B0D78 && cz >= 0 && cz < D_800B0D7C) {
        i = cz * D_800B0D78 + cx;
        list = (u16 *)(D_800B0E34 + D_800B0F40[i]);
        n = D_800B0FB0[i];
        for (i = 0; i < n; i++) {
            f = (Face *)(D_800B0FA4 + *list++);
            fl = f->flags;
            if (fl & 0x20)
                continue;
            fl >>= 7;
            a = (V3 *)(D_800B0F90 + f->v[0]);
            b = (V3 *)(D_800B0F90 + f->v[1]);
            c = (V3 *)(D_800B0F90 + f->v[2]);
            if (fl) {
                e = (V3 *)(D_800B0F90 + f->v[3]);
                if (Side(x, z, a, c)) {
                    if (!Side(x, z, c, e) || !Side(x, z, e, a))
                        continue;
                    h = GetTriangleHeight(x, z, a, c, e);
                } else {
                    if (!Side(x, z, a, b) || !Side(x, z, b, c))
                        continue;
                    h = GetTriangleHeight(x, z, a, b, c);
                }
            } else {
                if (!Side(x, z, a, b) || !Side(x, z, b, c) || !Side(x, z, c, a))
                    continue;
                h = GetTriangleHeight(x, z, a, b, c);
            }
            if (f->type == 3) {
                if (h < D_800B0A54) {
                    D_800B0A54 = h;
                    D_800B0F8C = f;
                }
            } else if (f->flags & 0x40) {
                d = abs(h - y);
                if (D_800B0C84 == 0 || d < bestW) {
                    D_800B0C9C = h;
                    D_800B0C84 = f;
                    bestW = d;
                }
            } else {
                d = abs(h - y);
                if (gGroundFace == 0 || d < bestF) {
                    bestF = d;
                    gGroundY = h;
                    gGroundFace = f;
                }
                if (!(h < y)) {
                    d = h - y;
                    if (gCeilingFace == 0 || d < bestU) {
                        bestU = d;
                        gCeilingY = h;
                        gCeilingFace = f;
                    }
                }
                D_800B0AE4 = 1;
            }
        }
        D_800B0C00 = gGroundY;
        if (D_800B0C84 != 0 && abs(D_800B0C9C - y) < abs(gGroundY - y))
            D_800B0C00 = D_800B0C9C;
        if (abs(D_800B0A54 - y) < abs(D_800B0C00 - y))
            D_800B0C00 = D_800B0A54;
        if (gCeilingFace == 0) {
            gCeilingY = gGroundY;
            gCeilingFace = gGroundFace;
        }
    }
}
