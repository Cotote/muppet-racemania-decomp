#include "names.h"
extern int D_800E3378[];
int gNumProfileMarks;  /* defined in this module ($gp) */
extern int GetRCnt(int);
void ProfileReset(void) {
    D_800E3378[0] = GetRCnt(0xF2000001);
    gNumProfileMarks = 1;
}
