#include "names.h"
/* PlayLoopSound - plays/updates a looping positional sound for `owner` (engine noises etc.): finds the
 * owner's slot (or a free one), restarts the voice if the sound changed, otherwise updates its volume
 * and glides its pitch towards `pitch` over `ramp` ticks; returns the average output volume, or -1
 * when no slot is free. PlayScaled is an inline copy of KeyOnScaled (same file as PlaySound). */
typedef struct {
    int owner;              /* 0x00 */
    short prog;             /* 0x04 */
    short pitch;            /* 0x06 current */
    short p0;               /* 0x08 target */
    short p1;               /* 0x0A start */
    short ramp;             /* 0x0C */
    short vol;              /* 0x0E */
    short time;             /* 0x10 */
    short voice;            /* 0x12 */
    short vl, vr;           /* 0x14 */
} Loop;
extern Loop D_800D8AB0[];
extern short gSoundVolume;
short D_800B0728;
extern int gTicks;
extern int SsUtKeyOn(short, short, short, short, short, short, short);
extern void MoveSoundsOffVoice(int, int);
extern void SsUtKeyOnV(short, short, int, int, int, int, int, int);
extern void SsUtSetDetVVol(short, short, short);
extern void EnterCriticalSection(void);
extern void ExitCriticalSection(void);
extern void SpuSetVoicePitch(short, int);

static inline short PlayScaled(short a, short b, short c, short d, short e, short l, short r) {
    short vl, vr;
    vl = l * gSoundVolume >> 7;
    vr = r * gSoundVolume >> 7;
    if (vl > 160) vl = 160;
    if (vr > 160) vr = 160;
    return SsUtKeyOn(a, b, c, d, e, vl, vr);
}

int PlayLoopSound(int owner, int snd, int pitch, int vol, int ramp) {
    short i;
    int k;
    int l, r;
    short v;

    snd--;
    k = -1;
    for (i = 0; i < 8; i++) {
        if (owner == D_800D8AB0[i].owner) {
            k = i;
            i = 8;
        } else if (D_800D8AB0[i].voice == -1) {
            k = i;
        }
    }
    if (k == -1)
        return -1;
    EnterCriticalSection();
    l = vol;
    r = l;
    if (l < 0)
        l = 0;
    else if (l > 150)
        l = 150;
    if (r < 0)
        r = 0;
    else if (r > 150)
        r = 150;
    if (l > 0 && r > 0) {
        if (D_800D8AB0[k].owner == owner && D_800D8AB0[k].prog != snd && D_800D8AB0[k].time > 0) {
            SsUtKeyOnV(D_800D8AB0[k].voice, D_800B0728, 0, 0, 0x22, 0, 0, 0);
            D_800D8AB0[k].voice = -1;
        }
        D_800D8AB0[k].time = 6;
        D_800D8AB0[k].owner = owner;
        D_800D8AB0[k].prog = snd;
        D_800D8AB0[k].vl = l;
        D_800D8AB0[k].vr = r;
        D_800D8AB0[k].vol = 0;
        l = l * gSoundVolume >> 7;
        r = r * gSoundVolume >> 7;
        if (l > 160)
            l = 160;
        if (r > 160)
            r = 160;
        v = D_800D8AB0[k].voice;
        if (v == -1) {
            D_800D8AB0[k].voice = PlayScaled(D_800B0728, snd / 128, snd & 0x7F, pitch / 128, pitch & 0x7F, l, r);
            D_800D8AB0[k].pitch = pitch;
            D_800D8AB0[k].ramp = ramp;
            D_800D8AB0[k].p0 = pitch;
            D_800D8AB0[k].p1 = pitch;
            if (D_800D8AB0[k].voice != v)
                MoveSoundsOffVoice(D_800D8AB0[k].voice, k);
        } else {
            SsUtSetDetVVol(v, l << 6, r << 6);
            if (D_800D8AB0[k].ramp > 0) {
                D_800D8AB0[k].ramp -= gTicks;
                if (D_800D8AB0[k].ramp < 0)
                    D_800D8AB0[k].ramp = 0;
            } else {
                D_800D8AB0[k].ramp = ramp;
                D_800D8AB0[k].p1 = D_800D8AB0[k].p0;
                D_800D8AB0[k].p0 = pitch;
            }
            if (ramp != 0)
                D_800D8AB0[k].pitch = (D_800D8AB0[k].p1 * D_800D8AB0[k].ramp + D_800D8AB0[k].p0 * (ramp - D_800D8AB0[k].ramp)) / ramp;
            else
                D_800D8AB0[k].pitch = D_800D8AB0[k].p0;
            SpuSetVoicePitch(D_800D8AB0[k].voice, (D_800D8AB0[k].pitch >> 2) & 0xFFFF);
        }
    }
    ExitCriticalSection();
    return (l + r) / 2;
}
