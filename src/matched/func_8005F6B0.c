#include "names.h"
void SsInit(void);
void SsSetTickMode(int);
void SsSetTickCallback(void *);
void SsUtReverbOn(void);
void SsSetMVol(int, int);
void UpdateSounds();
typedef struct { short f0; short f2; char pad[20]; } S24;
extern S24 gSoundSlots[];

void InitSound(void) {
    int i;

    SsInit();
    {
        short none = -1;
        /* steps a byte offset through the 8 entries, last to first */
        for (i = 7 * sizeof(S24); i >= 0; i -= sizeof(S24)) {
            ((S24 *)((char *)gSoundSlots + i))->f2 = none;
        }
    }
    SsSetTickMode(1);
    SsSetTickCallback(UpdateSounds);
    SsUtReverbOn();
    SsSetMVol(127, 127);
}
