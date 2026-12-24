#include "names.h"
extern short gFadeB, gFadeG, gFadeLevel, gFadeTarget;
extern short gFadeR;
extern unsigned char gFadeSpeed;
extern int gTicks;
extern signed char D_800B0BDC;
extern signed char D_800B0EBE;
extern signed char gFadeDone;

void UpdateFade(void) {
    short v;

    D_800B0EBE = 0;
    D_800B0BDC = 0;
    gFadeDone = 0;
    if (gFadeLevel < gFadeTarget) {
        gFadeLevel += gFadeSpeed * gTicks;
        if (gFadeTarget < gFadeLevel) {
            gFadeLevel = gFadeTarget;
        }
        D_800B0EBE = 1;
    } else if (gFadeTarget < gFadeLevel) {
        gFadeLevel -= gFadeSpeed * gTicks;
        if (gFadeLevel < gFadeTarget) {
            gFadeLevel = gFadeTarget;
        }
        D_800B0BDC = 1;
    } else {
        gFadeSpeed = 0;
        gFadeDone = 1;
    }
    v = gFadeLevel / 2;
    gFadeB = v;
    gFadeG = v;
    gFadeR = v;
}
