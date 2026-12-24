#include "names.h"
short SsUtKeyOnV(short, short, int, int, int, int, int, int);
void SsUtKeyOffV(short);
short D_800B0728;
typedef struct { short f0; char pad[22]; } S24;
extern S24 gSoundSlots[];

void StopAllVoices(void) {
    short i;

    for (i = 0; i < 24; i++) {
        SsUtKeyOffV(SsUtKeyOnV(i, D_800B0728, 0, 1, 44, 0, 0, 0));
    }
    for (i = 0; i < 8; i++) {
        gSoundSlots[i].f0 = 0;
    }
}
