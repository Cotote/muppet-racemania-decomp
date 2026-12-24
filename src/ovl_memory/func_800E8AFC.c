#include "memcard.h"
extern int gTicks;
extern short D_800B0C1A;
void DrawFade(int, int, int);
void LoadSlide(int);

/* background slide show: fades one picture out, loads the next of 11, fades it in */
void UpdateSlideShow(int *timer, int *picture, int length) {
    int v;

    v = *timer - gTicks;
    *timer = v;
    if (v < 60) {
        if (v >= 45) {
            v = v - 44;
            DrawFade(v * 8, v * 8, v * 8);
        } else if (v >= 16) {
            if (D_800B0C1A != 0)
                LoadSlide(*picture);
        } else if (v > 0) {
            D_800B0C1A = 2;
            v = 16;
            v -= *timer;
            DrawFade(v * 8, v * 8, v * 8);
        } else {
            if (++*picture > 10)
                *picture = 0;
            *timer = length;
        }
    }
}
