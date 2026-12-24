#include "names.h"
typedef struct { unsigned short flags; char pad[10]; } CourseInfo;
void DrawFogBand(int, int, int, int, int);
extern CourseInfo D_800ACB3A[];
extern signed char gViewIndex;
extern signed char gSplitScreen;
extern int gCourse;

void DrawFogBands(void) {
    unsigned short flags = D_800ACB3A[gCourse].flags;
    int t;

    if (flags & 8) {
        t = (gViewIndex + 1) * 1400;
        if (flags & 0x10) {
            if (gSplitScreen != 0) {
                DrawFogBand(t - 600, 0, 128, 128, 128);
                DrawFogBand(t - 565, 1, 128, 128, 128);
                DrawFogBand(t - 1, 2, 128, 128, 128);
            } else {
                DrawFogBand(t - 530, 0, 128, 128, 128);
                DrawFogBand(t - 515, 1, 128, 128, 128);
                DrawFogBand(t - 1, 2, 128, 128, 128);
            }
        } else {
            if (gSplitScreen != 0) {
                DrawFogBand(t - 500, 0, 128, 128, 128);
                DrawFogBand(t - 490, 1, 128, 128, 128);
                DrawFogBand(t - 480, 2, 128, 128, 128);
                DrawFogBand(t - 1, 3, 128, 128, 128);
            } else {
                DrawFogBand(t - 470, 0, 128, 128, 128);
                DrawFogBand(t - 465, 1, 128, 128, 128);
                DrawFogBand(t - 460, 2, 128, 128, 128);
                DrawFogBand(t - 1, 3, 128, 128, 128);
            }
        }
    }
}
