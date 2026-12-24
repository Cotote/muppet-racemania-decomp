#include "common.h"
/* FindRacerPath - finds which track path (and which node on it) the racer is closest to, checking only
 * the path it was on or paths whose bounding box contains it; then works out its signed distance
 * across the path, the path's width limits, which side of the bend it is on, and its heading error. */
typedef struct {
    short start;            /* 0x00 first node */
    short count;            /* 0x02 */
    u8 pad04[8];
    int minx, miny, minz;   /* 0x0C */
    int maxx, maxy, maxz;   /* 0x18 */
} Path;                     /* 0x24 */
typedef struct {
    int x, y, z;            /* 0x00 */
    short ang;              /* 0x0C */
    u8 left, right;         /* 0x0E */
} Node;                     /* 0x10 */
typedef struct {
    int x, y, z;            /* 0x000 */
    short pad0C;
    short ang;              /* 0x00E */
    u8 pad10[0x3E4];
    int f3F4, f3F8, f3FC;   /* 0x3F4 */
    u8 pad400[0x8C];
    short f48C;             /* 0x48C */
    u8 pad48E[0xA];
    short path;             /* 0x498 */
    short node;             /* 0x49A */
    u8 pad49C[0x2F];
    u8 f4CB;                /* 0x4CB */
    u8 pad4CC[0x34];
    u8 f500;                /* 0x500 */
} Racer;
Node *gPathNodes;
Path *gPathSegments;
int D_800B0D5C;
extern short gSinTable[];
extern short *gCosTable;

void FindRacerPath(Racer *r) {
    int bi, bj;
    u32 best;
    int j;
    int x5, y5, z5;
    int x9, y9, z9;
    Path *p;
    Node *n;
    int dx, dz;
    u32 dist;
    int i;
    int dy;
    short t;

    bi = -1;
    best = 0x7FFFFFFF;
    i = 0;
    bj = 0;
    r->f4CB = 0;
    x5 = r->x >> 5;
    y5 = r->y >> 5;
    z5 = r->z >> 5;
    x9 = r->x >> 9;
    y9 = r->y >> 9;
    z9 = r->z >> 9;
    for (p = gPathSegments; i < D_800B0D5C; i++, p++) {
        if (r->path == -1 || i == r->path ||
            (x5 >= p->minx && p->maxx >= x5 && y5 >= p->miny && p->maxy >= y5 && z5 >= p->minz && p->maxz >= z5)) {
            n = &gPathNodes[p->start];
            for (j = 1; j < p->count - 1; j++, n++) {
                dy = (n->x >> 4) - x9;
                dx = dy * dy;
                dy = (n->y >> 4) - y9;
                dz = (n->z >> 4) - z9;
                dist = dx + dy * dy + dz * dz;
                if (dist < best) {
                    best = dist;
                    bi = i;
                    bj = j;
                }
            }
        }
    }
    r->path = bi;
    r->node = bj;
    if (bi == -1)
        return;
    p = &gPathSegments[bi];
    if (bj == 0 || bj == p->count - 1)
        return;
    n = &gPathNodes[p->start + bj];
    i = -n->ang & 0xFFF;
    x9 = (((r->x >> 5) - n->x) * gCosTable[i] + ((r->z >> 5) - n->z) * gSinTable[i]) / 16384;
    r->f3FC = x9;
    r->f3F4 = -n->left * 8;
    r->f3F8 = n->right * 8;
    if (bj < p->count - 2) {
        i = n[0].ang;
        j = n[1].ang;
    } else if (bj >= 2) {
        i = n[-1].ang;
        j = n[0].ang;
    } else {
        j = n[0].ang;
        i = j;
    }
    dy = j - i;
    if (dy > 0x800)
        dy -= 0x1000;
    else if (dy < -0x800)
        dy += 0x1000;
    if ((dy >= 0 && r->f3FC >= 0) || (dy <= 0 && r->f3FC <= 0))
        r->f500 = 1;
    else
        r->f500 = 0;
    if (bj > 0 && bj < p->count - 1) {
        r->f48C = t = n->ang - r->ang;
        if (t > 0x800)
            r->f48C = t - 0x1000;
        else if (t < -0x800)
            r->f48C = t + 0x1000;
    }
}
