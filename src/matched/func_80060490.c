#include "names.h"
int D_800B0758;  /* defined in this module ($gp) */
char gMusicTrack;  /* defined in this module ($gp) */
extern void PlayXaTrack(void);
void PlayMusicLooped(char a) {
    D_800B0758 = 1;
    gMusicTrack = a;
    PlayXaTrack();
}
