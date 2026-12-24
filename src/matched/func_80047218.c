#include "names.h"
int GetRCnt(unsigned int);
extern int D_800ABBA8;
extern int D_800ABBD4;
int D_800B0624;
int D_800B0628;
short D_800B0C9A;
unsigned int gNumProfileMarks;
extern int D_800C1CE0[];
extern int D_800E3378[];

void SetSkyScroll(int a, int b) {
    int *p;
    int q;
    int r;

    p = &D_800ABBA8;
    if (D_800B0C9A != 0) {
        p = &D_800ABBD4;
    }
    q = a / *p * *p;
    r = a - q;
    if (r < 0) {
        r = *p + a - q;
    }
    D_800B0624 = r;
    D_800B0628 = b;
}

void ProfileMark(int r, int g, int b) {
    int t;

    if (gNumProfileMarks < 64) {
        t = GetRCnt(0xF2000001);
        D_800E3378[gNumProfileMarks] = t;
        D_800C1CE0[gNumProfileMarks++] = r + (g << 8) + (b << 16) + 0x61000000;
    }
}
