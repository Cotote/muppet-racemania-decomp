#include "names.h"
typedef struct { unsigned short flags; char pad[10]; } CourseInfo;
extern int D_800A8840;
extern CourseInfo D_800ACB3A[];
int D_800B0B00;
extern short gEvent;
extern signed char gSplitScreen;
int D_800B0CD0;
int gDrawDistance;
extern short gMode;
int D_800B0DE8;
int D_800B0E3C;
extern int gCourse;

void SetDrawDistance(short mirror) {
    if (gEvent == 3 && gMode != 0) {
        if (mirror != 0 || gCourse == 12 || gCourse == 23) {
            gDrawDistance = 2386;
        } else {
            gDrawDistance = 5000;
        }
    } else if (D_800ACB3A[gCourse].flags & 4) {
        gDrawDistance = mirror ? 0x600 : 2386;
    } else {
        gDrawDistance = mirror ? 4000 : 5000;
    }
    D_800B0DE8 = gDrawDistance - 0x180;
    D_800B0CD0 = gDrawDistance;
    D_800B0B00 = 1199 - D_800A8840;
    if (gSplitScreen != 0) {
        D_800B0E3C = 290;
    } else {
        D_800B0E3C = 580;
    }
}
