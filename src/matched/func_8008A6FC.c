#include "names.h"
void InitFrameBuffers(int);
void ShowNextPicture(void);
void SetSkyScroll(int, int);
void StartFade(int, int);
void DrawLoadingBar(void);
void WaitAndFlip(int);
void UpdateFade(void);
void WaitForStart(void);
void InitDisplay(void);
extern short gFadeLevel;
extern short D_800B0814;
extern int gTicks;
short gLoadingBar;
short D_800B0EAE;
extern unsigned char gFadeDone;

void ShowPicture(int mode, short secs) {
    short n;
    short wait;

    D_800B0814 = mode;
    wait = secs * 60;
    InitFrameBuffers(mode);
    n = 0;
    ShowNextPicture();
    SetSkyScroll(0, -8);
    gFadeLevel = 0;
    StartFade(128, 8);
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
    while (wait > 0) {
        WaitAndFlip(1);
        wait--;
    }
    WaitForStart();
    InitDisplay();
}
