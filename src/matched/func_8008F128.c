#include "names.h"
extern short gCourseFlags[6][4][4];
extern unsigned char D_800E02B0[];

void UnlockAllCourses(void) {
    short i, j;

    for (j = 0; j < 6; j++) {
        for (i = 0; i < 4; i++) {
            gCourseFlags[j][i][0] |= i < 3 ? 3 : 1;
        }
    }
    D_800E02B0[0] |= 1;
    D_800E02B0[2] |= 1;
    D_800E02B0[4] |= 1;
}
