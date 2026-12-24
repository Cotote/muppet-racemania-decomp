#include "common.h"
/* PlaySound - plays sound effect `id` (1-based: bank * 128 + program) at `pitch` with left/right
 * volume, then moves any older sound off the voice it got (MoveSoundsOffVoice).
 * UpdateSounds - per-frame update of the 8 sound slots: stops finished ones, fades the volume of the
 * rest in (first 12 ticks from the end) or out, then flushes the SPU.
 * PlayScaled is an inline copy of KeyOnScaled (same source file). */
typedef struct { short prog, tone; u8 pad[6]; short vol; short time; short voice; short vl, vr; short pad2[2]; } Snd;
extern Snd D_800D8AB4[];
extern short gSoundVolume;
short D_800B0728;
extern char D_800B4948[];
extern int SsUtKeyOn(short, short, short, short, short, short, short);
extern void MoveSoundsOffVoice(int, int);
extern void SsUtKeyOnV(short, short, int, int, int, int, int, int);
extern void SsUtSetDetVVol(short, short, short);
extern void SsSeqCalledTbyT(void);
extern void SpuGetAllKeysStatus(char *);

static inline short PlayScaled(short a, short b, short c, short d, short e, short l, short r) {
    short vl, vr;
    vl = l * gSoundVolume >> 7;
    vr = r * gSoundVolume >> 7;
    if (vl > 160) vl = 160;
    if (vr > 160) vr = 160;
    return SsUtKeyOn(a, b, c, d, e, vl, vr);
}

void PlaySound(int id, int pitch, short l, short r) {
    short v;

    id--;
    v = PlayScaled(D_800B0728, id / 128, id & 0x7F, pitch / 128, pitch & 0x7F, l, r);
    if (v != -1)
        MoveSoundsOffVoice(v, -1);
}

void UpdateSounds(void) {
    int i;
    short v;

    for (i = 0; i < 8; i++) {
        if (D_800D8AB4[i].voice >= 0) {
            if (D_800D8AB4[i].time <= 0) {
                SsUtKeyOnV(D_800D8AB4[i].voice, D_800B0728, 0, 0, 0x22, 0, 0, 0);
                D_800D8AB4[i].voice = -1;
                D_800D8AB4[i].time = 0;
                continue;
            }
            if (D_800D8AB4[i].time >= 13) {
                v = D_800D8AB4[i].vol;
                if (v < 0x40) {
                    v += 8;
                    D_800D8AB4[i].vol = v;
                    SsUtSetDetVVol(D_800D8AB4[i].voice, v * D_800D8AB4[i].vl, v * D_800D8AB4[i].vr);
                }
            } else {
                v = D_800D8AB4[i].vol;
                if (v > 0) {
                    v -= 8;
                    D_800D8AB4[i].vol = v;
                    SsUtSetDetVVol(D_800D8AB4[i].voice, v * D_800D8AB4[i].vl, v * D_800D8AB4[i].vr);
                }
            }
            D_800D8AB4[i].time--;
        }
    }
    SsSeqCalledTbyT();
    SpuGetAllKeysStatus(D_800B4948);
}
