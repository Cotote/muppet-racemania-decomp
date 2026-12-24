#include "names.h"
void SetBossCharacters(void);
extern signed char gCourseGrid[9][4];
extern short gEvent;
extern signed char D_800B0E32;
extern signed char D_800B0E38;
extern int gCourse;

inline void FindCourseInGrid(short id, short *col, short *row) {
    short i, j;

    *col = -1;
    *row = -1;
    for (j = 0; j < 9; j++) {
        for (i = 0; i < 4; i++) {
            if (id == gCourseGrid[j][i]) {
                *col = i;
                *row = j;
                return;
            }
        }
    }
}

void SetEventFromCourse(void) {
    short col, row;

    SetBossCharacters();
    FindCourseInGrid(gCourse, &col, &row);
    D_800B0E38 = row;
    D_800B0E32 = col;
    if (row < 6) {
        if (col == 3) {
            gEvent = 3;
            return;
        }
        if (col == 1) {
            gEvent = 1;
            return;
        }
    }
    if (gCourse == 30 || gCourse == 27 || (row < 6 && col == 2) || row == 8) {
        gEvent = 2;
    } else {
        gEvent = 0;
    }
}
