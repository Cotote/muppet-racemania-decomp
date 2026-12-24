#include "common.h"
/* GetTrackEdgePoints - track edge lookup: level sections 17 and 18 hold matching point lists (two edges of
 * the track). For point idx, projects (x, z) onto the segment towards idx+1 and writes the
 * interpolated points of both edges to o1/o2 (<< 5), clamping to the ends; D_800B0AE8 gets the
 * fraction along the segment (0..0x80). */
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; u16 pad; P3 pts[1]; } CPList;
short D_800B0AE8;
extern CPList *gLevelSections[];
extern short *gCosTable;
extern short gSinTable[];
extern int ratan2(int, int);

void GetTrackEdgePoints(int x, int z, short idx, int *o1, int *o2) {
    int d[2];
    P3 *a, *b;
    int ang;
    int sn;
    int u, n;
    int dx, dy, dz;

    if (gLevelSections[17] != 0 && gLevelSections[18] != 0 && gLevelSections[17]->n == gLevelSections[18]->n) {
        a = &gLevelSections[17]->pts[idx];
        b = &gLevelSections[18]->pts[idx];
        ang = -ratan2(b[0].x - a[0].x, b[0].z - a[0].z) & 0xFFF;
        dx = x - a[0].x;
        dz = z - a[0].z;
        dz = dx * (gCosTable[ang] >> 2) + dz * (gSinTable[ang] >> 2);
        n = dz / 4095;
        d[0] = n;
        if (n <= 0) {
            o1[0] = a[0].x << 5;
            o1[1] = a[0].y << 5;
            o1[2] = a[0].z << 5;
            o2[0] = b[0].x << 5;
            o2[1] = b[0].y << 5;
            o2[2] = b[0].z << 5;
            D_800B0AE8 = 0;
            return;
        }
        ang = -ratan2(b[1].x - a[1].x, b[1].z - a[1].z) & 0xFFF;
        dx = x - a[1].x;
        dz = a[1].z;
        sn = gSinTable[ang] >> 2;
        dz = dx * (gCosTable[ang] >> 2) + (z - dz) * sn;
        n = dz / 4095;
        d[1] = n;
        if (n >= 0) {
            o1[0] = a[1].x << 5;
            o1[1] = a[1].y << 5;
            o1[2] = a[1].z << 5;
            o2[0] = b[1].x << 5;
            o2[1] = b[1].y << 5;
            o2[2] = b[1].z << 5;
            D_800B0AE8 = 0x80;
            return;
        }
        u = d[0] - d[1];
        dx = a[1].x - a[0].x;
        dy = a[1].y - a[0].y;
        dz = a[1].z - a[0].z;
        o1[0] = (a[0].x << 5) + dx * (d[0] << 5) / u;
        o1[1] = (a[0].y << 5) + dy * (d[0] << 5) / u;
        o1[2] = (a[0].z << 5) + dz * (d[0] << 5) / u;
        dx = b[1].x - b[0].x;
        dy = b[1].y - b[0].y;
        dz = b[1].z - b[0].z;
        o2[0] = (b[0].x << 5) + dx * (d[0] << 5) / u;
        o2[1] = (b[0].y << 5) + dy * (d[0] << 5) / u;
        o2[2] = (b[0].z << 5) + dz * (d[0] << 5) / u;
        D_800B0AE8 = (d[0] << 7) / u;
    }
}
