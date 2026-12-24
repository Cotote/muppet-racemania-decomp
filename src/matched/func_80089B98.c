#include "names.h"
typedef struct { char pad0[7]; signed char music; char pad8[4]; } CourseInfo;
extern signed char gCourseGrid[9][4];
extern CourseInfo gCourseInfo[];
signed char D_800B0A18;
signed char D_800B0A19;
signed char D_800B0A1A;
extern unsigned char *gRandomBytes;
extern short gCourseFlags[6][4][4];

signed char PickRandomMusic(void) {
    signed char cup;
    int slot;
    signed char t;
    signed char m;

again:
    cup = *gRandomBytes++ % 6;
    slot = *gRandomBytes++ & 3;
    if (!(gCourseFlags[cup][slot][0] & 1)) {
        goto again;
    }
    t = gCourseGrid[cup][slot];
    if (t == -1) {
        goto again;
    }
    m = gCourseInfo[t].music;
    if (m == -1 || m == D_800B0A18 || m == D_800B0A19 || m == D_800B0A1A) {
        goto again;
    }
    D_800B0A1A = D_800B0A19;
    D_800B0A19 = D_800B0A18;
    D_800B0A18 = m;
    return m;
}
