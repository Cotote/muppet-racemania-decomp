#include "names.h"
/* WaitForStart - attract/intro wait loop: runs frames (VSync, pad read) until the timer passes ~11 s or
 * Start is pressed (plays the confirm sound), then clears the two screen-fade values and returns 0. */
extern int SetSkyScroll(int, int);
extern int DrawLoadingBar(void);
extern int WaitAndFlip(int);
extern int PlaySound(int, int, int, int);
extern int StartFade(int, int);
extern int UpdateFade(void);
extern int InitDisplay(void);
extern short gFadeLevel;
extern int D_800B0624;
extern int D_800B0628;
extern unsigned char D_800B0812;
extern short D_800B0814;
extern int gTicks;
extern unsigned short gPadHeld[];
extern unsigned char gFadeDone;

int WaitForStart(void) {
    short t;
    short n;
    short skip;
    int unused[2];

    SetSkyScroll(0, -8);
    t = 0;
    n = 0;
    do {
        if (D_800B0814 == -2) {
            SetSkyScroll(0, -8);
            DrawLoadingBar();
        }
        WaitAndFlip(1);
        gTicks = 1;
        if (gFadeDone != 0) {
            skip = 0;
            if (!(D_800B0812 & 1)) {
                skip = 1;
                gPadHeld[0] |= 0x4000;
            }
            if ((gPadHeld[0] & 0x4000) || t >= 659) {
                if (skip == 0 && (gPadHeld[0] & 0x4000)) {
                    PlaySound(15, 0x1800, 0x60, 0x60);
                }
                StartFade(0, 8);
            }
        }
        UpdateFade();
        if (gFadeLevel == 0) {
            n++;
        }
        t += gTicks;
    } while (gFadeLevel != 0 || n < 3);
    InitDisplay();
    D_800B0624 = -0x8000;
    D_800B0628 = -0x8000;
    return 0;
}
