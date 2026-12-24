#include "names.h"
extern signed char D_800B07CB;
extern signed char D_800B07CC;
extern short D_800B07E4;
extern signed char gSplitScreen;
extern signed char D_800B0CBC;
extern signed char D_800B0CBD[];
extern short gMode;
extern unsigned char D_800C1DEF;
extern unsigned char D_800C1E38;
extern unsigned char D_800C1E39;
extern unsigned char D_800C1E49;
extern unsigned char D_800C1E4A;

void PickTournamentScreen(void) {
    short ok;

    D_800B0CBC = 0;
    D_800B0CBD[0] = -1;
    if (D_800B07CC != 0 || D_800B07CB == 2 || gSplitScreen != 0 ||
        ((D_800B07E4 != 0 || gMode == 18) && D_800C1DEF == 2)) {
        D_800B0CBD[0] = 1;
    }
    if (gMode != 18) {
        ok = D_800B07E4 != 0 && D_800C1E49 != 0 && D_800C1DEF == 2 && D_800C1E4A == 1;
        if (ok) {
            if (D_800C1E38 != 0) {
                D_800B0CBD[0] = -1;
            } else if (D_800C1E39 != 0) {
                D_800B0CBC = -1;
            }
        }
    }
    if (D_800B0CBD[0] != -1 && D_800B07CB == 0) {
        D_800B0CBD[0] = 0;
    }
}
