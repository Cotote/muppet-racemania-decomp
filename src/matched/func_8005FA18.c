#include "names.h"
void CdMix(void *);
void CdControl(int, int, int);
short D_800B0740;
short D_800B0744;
short D_800B0746;
short D_800B0748;
signed char gMusicTrack;
unsigned short gMusicFlags;
signed char D_800B0762;

void StopMusic(void) {
    char attr[4];

    if (gMusicTrack != -1) {
        if (gMusicFlags & 1) {
            D_800B0762 = 1;
        }
        gMusicFlags &= ~1;
        attr[0] = 0;
        attr[1] = 0;
        attr[2] = 0;
        attr[3] = 0;
        CdMix(attr);
        CdControl(9, 0, 0);
    }
    gMusicTrack = -1;
    D_800B0762 = 0;
    D_800B0740 = -1;
    D_800B0748 = -1;
    D_800B0746 = -1;
    D_800B0744 = -1;
}
