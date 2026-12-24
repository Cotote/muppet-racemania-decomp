/* verify-rodata: 0x80023678 */
#include "common.h"
/* ResetSaveData - resets the save data to defaults: best times per track/mode from a constant table
 * with a random unlocked character (and its kart) as holder, cup flags, unlocks (ResetCourseGrid /
 * ResetVehicleUnlocks) and the option bytes; then copies the whole block to the backup gSavedTimes. */
typedef struct { int time; s8 chr; u8 kart; short pad; } Record;
typedef struct { u8 open, f1; } Cup;
typedef struct {
    Record rec[9][4];       /* 0x000 */
    Cup cups[4];            /* 0x120 */
    u8 f128, f129, f12A;
    u8 pad12B[0xCD];
    u8 f1F8[8];             /* 0x1F8 */
    u8 f200, f201, f202, f203, f204, f205, f206, f207, f208, f209, f20A, f20B;
} Save;                     /* 0x20C */
typedef struct { u8 pad[0xE]; u8 flags; u8 id; u8 v; u8 pad2[3]; } CarInfo;
extern Save gBestTimes;
extern Save gSavedTimes;
extern u8 D_800C3028[];
extern CarInfo gCharacterIcons[];
extern int rand(void);
extern void ResetCourseGrid(void);
extern void ResetVehicleUnlocks(void);

void ResetSaveData(void) {
    int times[9][4] = {
        { 7194, 13674, 38814, 32862 }, { 12252, 15870, 31902, 57210 }, { 13428, 7722, 46842, 34416 },
        { 14190, 6882, 48006, 35172 }, { 12186, 10716, 34062, 43164 }, { 10614, 10296, 59394, 49860 },
        { 1620, 18840, 6264, 15426 }, { 18000, 18000, 18000, 18000 }, { 54000, 54000, 54000, 54000 },
    };
    short i, j;
    short k;
    int c;
    u8 cc;
    short d;

    ResetCourseGrid();
    for (i = 0; i < 9; i++) {
        d = 683;
        for (j = 0; j < 4; j++) {
            gBestTimes.rec[i][j].time = times[i][j];
        again:
            c = (short)(rand() / d);
            if (D_800C3028[c] == 0xFF || !(gCharacterIcons[c].flags & 1))
                goto again;
            cc = c;
            gBestTimes.rec[i][j].chr = cc;
            gBestTimes.rec[i][j].kart = gCharacterIcons[cc].id;
        }
    }
    for (k = 0; k < 4; k++) {
        gBestTimes.cups[k].open = k < 3;
        gBestTimes.cups[k].f1 = 0xF;
        gBestTimes.f1F8[k] = 3;
    }
    ResetVehicleUnlocks();
    gBestTimes.f200 = 0xC;
    gBestTimes.f201 = 0xC;
    gBestTimes.f204 = 1;
    gBestTimes.f205 = 1;
    gBestTimes.f1F8[0] = 3;
    gBestTimes.f1F8[1] = 3;
    gBestTimes.f1F8[2] = 3;
    gBestTimes.f1F8[3] = 3;
    gBestTimes.f1F8[4] = 3;
    gBestTimes.f1F8[5] = 3;
    gBestTimes.f202 = 0;
    gBestTimes.f203 = 0;
    gBestTimes.f206 = 0;
    gBestTimes.f207 = 0;
    gBestTimes.f20A = 8;
    gBestTimes.f208 = 0;
    gBestTimes.f209 = 0;
    gBestTimes.f1F8[6] = 0;
    gBestTimes.f1F8[7] = 0;
    gBestTimes.f128 = 0;
    gBestTimes.f129 = 0;
    gBestTimes.f12A = 0;
    gSavedTimes = gBestTimes;
}
