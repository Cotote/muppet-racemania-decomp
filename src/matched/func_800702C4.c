#include "names.h"
/* GetRailCamera - camera on rails: t (15-bit fraction of the lap) picks a point on path D_800D1C84 (position)
 * and D_800D1C88 (look-at), lerping between point i and i+1 with 6 fraction bits; results in 1/32 units.
 * Note: the 6-bit fraction reuses f (`f &= 0x3F`) after the index is taken. */
typedef struct { int x, y, z; } Vec3;
typedef struct { unsigned short count; short pad; Vec3 pts[1]; } Path;
extern Path *D_800D1C84;
extern Path *D_800D1C88;

void GetRailCamera(int t, Vec3 *pos, Vec3 *look) {
    Path *a = D_800D1C84;
    Path *b = D_800D1C88;
    int f;
    int i;
    Vec3 *p;

    f = (t & 0x7FFF) * (a->count << 6) / 0x8000;
    i = f / 64;
    p = &a->pts[i];
    f &= 0x3F;
    pos->x = (p[0].x << 5) + ((p[1].x - p[0].x) * f >> 1);
    pos->y = (p[0].y << 5) + ((p[1].y - p[0].y) * f >> 1);
    pos->z = (p[0].z << 5) + ((p[1].z - p[0].z) * f >> 1);
    p = &b->pts[i];
    look->x = (p[0].x << 5) + ((p[1].x - p[0].x) * f >> 1);
    look->y = (p[0].y << 5) + ((p[1].y - p[0].y) * f >> 1);
    look->z = (p[0].z << 5) + ((p[1].z - p[0].z) * f >> 1);
}
