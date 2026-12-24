#include "names.h"
extern short gFadeTarget, gFadeLevel, D_800AFECE;
extern char gFadeSpeed, gFadeDone;
void StartFade(short a, char b) {
    gFadeTarget = a * 2;
    gFadeSpeed = b;
    if (gFadeLevel != (short)(a * 2)) {
        gFadeDone = 0;
    }
    D_800AFECE = -1;
}
