#include "names.h"
void CdMix(void *);
void CdControl(int, int, int);
void CdControlF(int, int);
signed char gMusicTrack;
unsigned short gMusicFlags;
signed char D_800B0762;
extern unsigned char gMusicVolume;
extern unsigned char gSoundVolume;

void ResumeMusic(void) {
    unsigned char attr[4];
    unsigned char vol;

    if (gMusicTrack != -1) {
        if (D_800B0762 != 0) {
            D_800B0762 = 0;
            gMusicFlags |= 1;
        }
        if (gMusicTrack < 32) {
            vol = gMusicVolume;
        } else {
            vol = gSoundVolume;
        }
        attr[2] = vol;
        attr[0] = vol;
        attr[1] = 0;
        attr[3] = 0;
        CdMix(attr);
        CdControl(12, 0, 0);
        CdControlF(27, 0);
    }
}
