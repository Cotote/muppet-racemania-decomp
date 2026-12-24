#include "names.h"
short PickRandomMusic(void);
void PlayMusicOnce(int, int);
void PlayMusicLooped(int);
short D_800B0740;
short D_800B0744;
short D_800B0746;
short D_800B0748;
unsigned short gMusicFlags;
int D_800B0E84;
extern short gMode;

void UpdateMusicQueue(void) {
    int now;
    short unused[4]; /* unused local in the original: it only reserves 8 bytes of stack */

    if (!(gMusicFlags & 1)) {
        now = 0;
        if (gMode == 14) {
            D_800B0744 = PickRandomMusic();
            D_800B0748 = -1;
            D_800B0746 = -1;
            now = 1;
        }
    } else {
        now = 0;
    }
    if (D_800B0744 != -1 && (!(gMusicFlags & 1) || D_800B0740 == -1 || !(D_800B0740 & 0x8000))) {
        D_800B0740 = D_800B0744;
        if ((D_800B0744 & 0x8000) || now) {
            PlayMusicOnce(D_800B0744 & 0x3FFF, now);
        } else {
            PlayMusicLooped(D_800B0744 & 0x3FFF);
        }
        D_800B0744 = D_800B0746;
        D_800B0746 = D_800B0748;
        D_800B0748 = -1;
    }
}

void OnCdEvent(void) {
    D_800B0E84 = 1;
}
