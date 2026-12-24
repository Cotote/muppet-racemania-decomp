#include "common.h"
/* FindNearestNode - finds the track node (in node table `t`) nearest to world point (x, y, z):
 * mode 16 = binary-style search around `start` on a looped track, 8 = coarse-to-fine search from an
 * eighth of the lap, 32 = first node within a +-`range` box, otherwise a full scan (0x81, optionally
 * limited to `range` nodes from `start`) or a walk forwards (2) / backwards (4) from `start`.
 * Returns the node index (-1 if none); D_800C3068 gets the distance and D_800B0EB8 the step offset. */
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; u16 f2; P3 e[1]; } P3Tbl;
extern int D_800C3068;
int D_800B0EB8;
int SquareRoot0(u32);

#define DIST(q) (dx = ((q)->x >> 5) - x, dy = ((q)->y >> 5) - y, dz = ((q)->z >> 5) - z, \
                 dx * dx + dy * dy + dz * dz)

short FindNearestNode(int x, int y, int z, P3Tbl *t, short mode, short start, int range) {
    u32 best;
    short bi;
    P3 *e;
    short cnt;
    int px;
    int py;
    int pz;
    int dx;
    int dy;
    int dz;
    u32 d;
    short j;
    short half;
    short step;
    int q;
    short qq;
    short k;

    D_800C3068 = 0;
    D_800B0EB8 = 0;
    if (t == 0 || t->f2 == 0)
        return -1;
    bi = -1;
    best = -1;
    e = t->e;
    cnt = t->n;
    px = x;
    x >>= 5;
    py = y;
    y >>= 5;
    pz = z;
    z >>= 5;
    if (mode == 16) {
        bi = start;
        best = DIST(&e[start]);
        half = cnt / 2;
        j = start + half;
        if (j >= cnt)
            j -= cnt;
        d = DIST(&e[j]);
        if (d < best) {
            best = d;
            bi = j;
        }
        for (step = cnt / 4; step > 0; step /= 2) {
            j = bi - step;
            if (j < 0)
                j += cnt;
            d = DIST(&e[j]);
            if (d < best) {
                best = d;
                bi = j;
            }
            j = bi + step;
            if (j >= cnt)
                j -= cnt;
            d = DIST(&e[j]);
            if (d < best) {
                best = d;
                bi = j;
            }
        }
        D_800B0EB8 = bi - start;
        if (D_800B0EB8 > 0) {
            if (half < D_800B0EB8)
                D_800B0EB8 -= cnt;
        } else if (D_800B0EB8 < 0) {
            if (D_800B0EB8 < -half)
                D_800B0EB8 += cnt;
        }
    } else if (mode == 8) {
        q = cnt / 8;
        k = q;
        qq = cnt / 4;
        bi = k;
        best = DIST(&e[k]);
        k += qq;
        d = DIST(&e[k]);
        if (d < best) {
            best = d;
            bi = k;
        }
        k += cnt / 4;
        d = DIST(&e[k]);
        if (d < best) {
            best = d;
            bi = k;
        }
        k += qq;
        step = q;
        if (k + step >= cnt)
            k--;
        d = DIST(&e[k]);
        if (d < best) {
            best = d;
            bi = k;
        }
        for (; step > 0; step /= 2) {
            j = bi - step;
            d = DIST(&e[j]);
            if (d < best) {
                best = d;
                bi = j;
            }
            j = bi + step;
            d = DIST(&e[j]);
            if (d < best) {
                best = d;
                bi = j;
            }
        }
    } else if (mode == 32) {
        best = range * 2;
        for (j = 0; j < cnt; j++, e++) {
            if ((u32)(e->x - px + range) < best && (u32)(e->y - py + range) < best &&
                (u32)(e->z - pz + range) < best)
                return j;
        }
    } else if (mode & 0x81) {
        if ((mode & 0x80) && start + (range - 1) < cnt) {
            e += start;
            cnt = range;
            k = 1;
        } else {
            k = 0;
        }
        for (j = 0; j < cnt; j++, e++) {
            d = DIST(e);
            if (d < best && (range == 0 || d <= range)) {
                best = d;
                bi = j;
            }
        }
        if (k)
            bi += start;
    } else if (mode & 6) {
        bi = start;
        best = DIST(&e[start]);
        if (mode & 2) {
            j = start + 1;
            for (k = 0; k < range; k++, j++) {
                if (j >= cnt)
                    j -= cnt;
                d = DIST(&e[j]);
                if (d < best) {
                    best = d;
                    bi = j;
                    D_800B0EB8 = k + 1;
                }
            }
        }
        if (mode & 4) {
            j = start - 1;
            for (k = 0; k < range; k++, j--) {
                if (j < 0)
                    j += cnt;
                d = DIST(&e[j]);
                if (d < best) {
                    best = d;
                    bi = j;
                    D_800B0EB8 = ~k;
                }
            }
        }
    }
    if (bi != -1)
        D_800C3068 = SquareRoot0(best) << 5;
    return bi;
}
