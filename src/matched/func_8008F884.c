/* verify-rodata: 0x80023750 */
#include "common.h"
/* ApplyCheat - applies a menu/grid mode: 0/1 rebuild the grid, 2-4 set a flag bit on every cell of
 * the 6x4 grid (plus an extra cell), 6 resets the four column states, 7 clears all 9 rows to 0x1FF;
 * then refreshes the grid and clears the selection. */
typedef struct { u8 pad[6]; u16 flags; } Cell;
typedef struct { u8 a, b; } Col;
extern Cell gBestTimes[9][4];
extern Col D_800E02B0[4];
extern u8 D_800E02B9;
extern int D_800E02BC;
extern u8 D_800E0388[];
extern s8 D_800B0800;
extern void UnlockAllCourses(void);
extern void ResetUnlocks(void);
extern void ResetCourseGrid(void);
extern void ResetVehicleUnlocks(void);
extern void CheckUnlocks(void);

void ApplyCheat(short mode) {
    short i, j;
    short k, l;

    switch (mode) {
    case 0:
        UnlockAllCourses();
        break;
    case 1:
        ResetUnlocks();
        break;
    case 2:
        for (i = 0; i < 6; i++)
            for (j = 0; j < 4; j++)
                gBestTimes[i][j].flags |= 8;
        gBestTimes[6][0].flags |= 1;
        break;
    case 3:
        for (i = 0; i < 6; i++)
            for (j = 0; j < 4; j++)
                gBestTimes[i][j].flags |= 0x10;
        gBestTimes[6][1].flags |= 1;
        break;
    case 4:
        for (i = 0; i < 6; i++)
            for (j = 0; j < 4; j++)
                gBestTimes[i][j].flags |= 0x20;
        gBestTimes[6][2].flags |= 1;
        D_800E02BC |= 0x01000000;
        break;
    case 6:
        D_800E02B9 = 0;
        ResetCourseGrid();
        for (i = 0; i < 4; i++) {
            D_800E02B0[i].a = i < 3;
            D_800E02B0[i].b = 0xF;
            D_800E0388[i] = 3;
        }
        ResetVehicleUnlocks();
        break;
    case 7:
        ResetUnlocks();
        for (k = 0; k < 9; k++)
            for (l = 0; l < 4; l++)
                gBestTimes[k][l].flags = 0x1FF;
        for (k = 0; k < 4; k++) {
            D_800E02B0[k].a = 3;
            D_800E02B0[k].b = 0x24;
        }
    case 5:
        D_800E02B9 = 3;
        break;
    }
    CheckUnlocks();
    D_800B0800 = -1;
}
