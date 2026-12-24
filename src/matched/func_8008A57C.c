#include "names.h"
void SetSkyScroll(int, int);
void DrawLoadingBar(void);
void WaitAndFlip(int);
short gLoadingBar;
short D_800B0EAE;

void StepLoadingBar(void) {
    short i;

    D_800B0EAE += 2;
    while (gLoadingBar < D_800B0EAE) {
        gLoadingBar++;
        for (i = 0; i < 2; i++) {
            SetSkyScroll(0, -8);
            DrawLoadingBar();
            WaitAndFlip(1);
        }
    }
}

void ShowNextPicture(void);
void StartFade(int, int);
void UpdateFade(void);
extern short gFadeLevel;
extern short D_800B0814;
extern int gTicks;
extern unsigned char gFadeDone;

/* fades the screen in and waits until the fade is done */
void FadeInLoadingScreen(void) {
    short n;

    ShowNextPicture();
    SetSkyScroll(0, -8);
    gFadeLevel = 0;
    StartFade(128, 8);
    n = 0;
    gLoadingBar = 0;
    D_800B0EAE = 0;
    do {
        if (D_800B0814 == -2) {
            SetSkyScroll(0, -8);
            DrawLoadingBar();
        }
        WaitAndFlip(1);
        gTicks = 2;
        if (gFadeDone != 0) {
            n++;
        }
        UpdateFade();
    } while (gFadeDone == 0 || n < 3);
}
