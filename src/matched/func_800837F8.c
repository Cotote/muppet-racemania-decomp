#include "common.h"
/* UpdateRacePositions - per-frame race position/lap progress update for the player racer (D_800C3058[gNumRacers]),
 * then calls SortRacePositions(1/0) and counts down every racer's 0x4FF timer (restarted when 0x4BE changes).
 * Note: each branch calls SortRacePositions itself (the shared call is cross-jumped); a flag variable gives sltiu. */
typedef struct { u16 n; } Tbl;
typedef struct {
    int x, y, z;            /* 0x000 */
    u8 pad0C[0x388 - 0xC];
    int f388;               /* 0x388 */
    u8 pad38C[0x488 - 0x38C];
    short f488;             /* 0x488 */
    u8 pad48A[0x490 - 0x48A];
    short f490;             /* 0x490 */
    u8 pad492[0x4A8 - 0x492];
    u8 f4A8;                /* 0x4A8 */
    u8 pad4A9[0x4BE - 0x4A9];
    u8 f4BE;                /* 0x4BE */
    u8 f4BF;                /* 0x4BF */
    u8 pad4C0;
    u8 f4C1;                /* 0x4C1 */
    u8 pad4C2[0x4C7 - 0x4C2];
    u8 f4C7;                /* 0x4C7 */
    u8 pad4C8[0x4CA - 0x4C8];
    u8 f4CA;                /* 0x4CA */
    u8 pad4CB[0x4FF - 0x4CB];
    s8 f4FF;                /* 0x4FF */
    u8 pad500[4];
} Racer;
extern Racer gRacers[];
extern u8 D_800C3058[];
extern short gMode, gNumRacers, gEvent, D_800B0CC8, gNumLaps;
extern u16 gModeFlags;
extern int gRaceTime, gTicks;
extern Tbl *gLevelSections[];
int D_800B0EB8;
extern short FindNearestNode(int, int, int, Tbl *, int, int, int);
extern void SortRacePositions(int);

void UpdateRacePositions(void) {
    Racer *r;
    short i;
    short lim;
    if (gMode == 0xB || gMode == 0x14)
        return;
    r = &gRacers[D_800C3058[gNumRacers]];
    if (gEvent == 2 || (gModeFlags & 1)) {
        SortRacePositions(1);
    } else if (gEvent == 3) {
        if (D_800B0CC8 == 0 || gRaceTime == 0)
            return;
        if (r->f4C7 == 0) {
            r->f388 = (r->f490 << 7) + r->f4A8;
            if (gModeFlags & 4)
                r->f388 = ((gLevelSections[17]->n - 1) << 7) - r->f388;
        }
        SortRacePositions(0);
    } else {
        if (gLevelSections[7] == 0 || gRaceTime == 0)
            return;
        if (gMode == 0xA || gMode == 0x11) {
            if (gEvent == 2)
                SortRacePositions(1);
            else
                SortRacePositions(0);
        } else if (r->f4BF != gNumLaps) {
            r->f488 = FindNearestNode(r->x >> 5, r->y >> 5, r->z >> 5, gLevelSections[7], 0x10, r->f488, 0);
            if (r->f4BF != 0 || r->f4C1 != 1) {
                if (gModeFlags & 2)
                    r->f388 -= D_800B0EB8;
                else
                    r->f388 += D_800B0EB8;
                lim = gLevelSections[7]->n * gNumLaps;
                if (lim < r->f388)
                    r->f388 = lim;
            }
            SortRacePositions(0);
        } else {
            SortRacePositions(0);
        }
    }
    r = gRacers;
    for (i = 0; i < gNumRacers; i++, r++) {
        if (r->f4BE != r->f4CA && r->f4FF == 0) {
            r->f4CA = r->f4BE;
            r->f4FF = 30;
        }
        if (r->f4FF != 0) {
            r->f4FF -= gTicks;
            if (r->f4FF < 0)
                r->f4FF = 0;
        }
    }
}
