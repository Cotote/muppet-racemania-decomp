#include "common.h"
/* MoveSoundsOffVoice - restarts every playing sound that uses SPU voice `voice` (except slot `skip`) on a new
 * voice, with its stored program/tone and master-scaled volumes (capped at 160); repeats until stable.
 * PlayScaled is an inline copy of KeyOnScaled (same source file). */
typedef struct { short prog, tone; u8 pad[0xA]; short voice; short vl, vr; short pad2[2]; } Snd;
extern Snd D_800D8AB4[];
extern short gSoundVolume;
u16 D_800B0728;
extern int SsUtKeyOn(short, short, short, short, short, short, short);

static inline short PlayScaled(short a, short b, short c, short d, short e, short l, short r) {
    short vl, vr;
    vl = l * gSoundVolume >> 7;
    vr = r * gSoundVolume >> 7;
    if (vl > 160) vl = 160;
    if (vr > 160) vr = 160;
    return SsUtKeyOn(a, b, c, d, e, vl, vr);
}

void MoveSoundsOffVoice(int voice, int skip) {
    int again;
    int i;
    short prog;
    int tone;
    int v;
    do {
        again = 0;
        for (i = 0; i < 8; i++) {
            if (D_800D8AB4[i].voice == voice && skip != i) {
                prog = D_800D8AB4[i].prog;
                tone = D_800D8AB4[i].tone;
                v = PlayScaled(D_800B0728, prog / 128, prog & 0x7F, tone / 128, tone & 0x7F,
                                   D_800D8AB4[i].vl, D_800D8AB4[i].vr);
                skip = i;
                voice = v;
                again = 1;
                D_800D8AB4[i].voice = voice;
            }
        }
    } while (again == 1);
}
