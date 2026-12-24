#include "common.h"
/* ResetCourseGrid - resets the save-data cup grid (gCourseFlags): rows 0-5 locked except their first cell, row 6
 * gets the bonus bit, cells with no course (-1 in gCourseGrid or the course table) are flagged 0x40, and the
 * last two rows are filled with 0x1FF. */
typedef struct { s8 f0; u8 pad[11]; } Course12;
typedef struct { u16 flags; u16 pad[3]; } Cell;
extern Cell gCourseFlags[9][4];
extern s8 gCourseGrid[9][4];
extern Course12 D_800ACB3C[];

void ResetCourseGrid(void) {
    short i, j;
    s8 c;

    for (i = 0; i < 9; i++) {
        for (j = 0; j < 4; j++) {
            if (i < 7) {
                gCourseFlags[i][j].flags = i < 6;
                if (i == 6) gCourseFlags[i][j].flags |= 0x20;
                c = gCourseGrid[i][j];
                if (c == -1 || D_800ACB3C[c].f0 == -1) gCourseFlags[i][j].flags |= 0x40;
                if (i >= 6 || j != 2) gCourseFlags[i][j].flags |= 0x100;
            } else {
                gCourseFlags[i][j].flags = 0x1FF;
            }
        }
    }
}
