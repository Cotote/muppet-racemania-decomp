#include "common.h"
typedef struct {
    int px, py, pz;
    u8 pad00C[0x504 - 0xC];
} Player;
typedef struct {
    int x, y, z;
    int vy;
    int floor;
    int ceil;
    int active;
    int stick;
    short ang;
    int unk24;
} Bomb;
typedef struct { short first; short count; char pad4[6]; short type; char padC[0x24 - 0xC]; } Seg;
typedef struct { int x, y, z, pad; } Pt;
extern Bomb gChicken;
extern Pt *gPathNodes;
extern int gCeilingFace;
extern short D_800B0AE4;
extern int gCeilingY;
extern short gEvent;
extern u8 *gRandomBytes;
extern Seg *gPathSegments;
extern int D_800B0C84;
extern int D_800B0C9C;
extern int D_800B0D5C;
extern short gNumRacers;
extern Player gRacers[];
extern int rand(void);
extern void QueryGround(int, int, int);
extern int GetTrackProgress(int, int);

void PlaceChicken(void) {
    short n, i, k, j, div2;
    int div;
    int r;

    n = 0x41;
    gChicken.vy = 0;
again:
        if (n != 0) n--;
        if (D_800B0D5C != 0) {
            div = 0x7FFF / D_800B0D5C + 1;
        pick:
            k = rand() / (short)div;
            if (gPathSegments[k].type == 0x80) goto pick;
            div2 = 0x7FFF / gPathSegments[k].count + 1;
            j = rand() / div2;
            gChicken.x = gPathNodes[gPathSegments[k].first + j].x << 5;
            gChicken.y = gPathNodes[gPathSegments[k].first + j].y << 5;
            gChicken.z = gPathNodes[gPathSegments[k].first + j].z << 5;
        } else {
            i = *gRandomBytes++ >> 7;
            gChicken.x = gRacers[i].px + ((rand() - 0x4000) << 5);
            gChicken.y = gRacers[i].py + ((rand() - 0x4000) << 5);
            gChicken.z = gRacers[i].pz + ((rand() - 0x4000) << 5);
        }
        i = 0;
        r = n << 12;
        for (; i < gNumRacers; i++) {
            if ((u32)(gChicken.x - gRacers[i].px + r) < (n << 13)
                && (u32)(gChicken.z - gRacers[i].pz + r) < (n << 13)
                && (u32)(gChicken.y - gRacers[i].py + r) < (n << 13))
                goto again;
        }
        QueryGround(gChicken.x, gChicken.y, gChicken.z);
        if (D_800B0AE4 == 0) goto again;
    if ((gChicken.active = gCeilingFace) != 0) {
        gChicken.ceil = gCeilingY;
        gChicken.y = gCeilingY - 0x2000;
        QueryGround(gChicken.x, gChicken.y, gChicken.z);
        if (D_800B0C84 != 0 && D_800B0C9C < gChicken.ceil) {
            gChicken.floor = D_800B0C9C;
            gChicken.stick = D_800B0C84;
        } else {
            gChicken.stick = 0;
        }
    }
    gChicken.ang = *gRandomBytes++ * 16;
    if (gEvent == 3)
        gChicken.unk24 = GetTrackProgress(gChicken.x >> 5, gChicken.z >> 5);
}
