#include "names.h"
void CdMix(void *);
void CdControl(int, int, int);
signed char gMusicTrack;
unsigned short gMusicFlags;
signed char D_800B0762;

void PauseMusic(void) {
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
}
