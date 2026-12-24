/* verify-rodata: 0x80022CE0 */
#include "common.h"
/* LoadSoundBank - loads a sound bank pair: NAME + header-extension into D_800D21D0 and NAME + body
 * extension right after it, closes the previously open bank (stops its 24 voices) and opens the new one.
 * KeyOnScaled - plays a voice with left/right volume scaled by the master volume (max 160). */
extern char D_800B072C[], D_800B0730[];
extern u8 D_800D21D0[], gHeapArea[];
typedef struct { short used; u8 pad[0x16]; } Chan;
extern Chan gSoundSlots[];
extern short gSoundVolume;
short D_800B0728;
u8 *D_800B0E74;
extern void strcpy_(char *, char *);
extern void strcat(char *, char *);
extern int GetFileSize(char *);
extern int LoadFile(char *, u8 *);
extern void VSync(int);
extern short SsUtKeyOnV(short, short, int, int, int, int, int, int);
extern void SsUtKeyOffV(short);
extern void SsVabClose(short);
extern short SsVabOpenHead(u8 *, int);
extern short SsVabTransBody(u8 *, short);
extern void SsVabTransCompleted(int);
extern short SsUtKeyOn(short, short, short, short, short, short, short);

void LoadSoundBank(char *name) {
    char buf[40] = "";
    int size;
    short i;

    strcpy_(buf, name);
    strcat(buf, D_800B072C);
    size = (GetFileSize(buf) + 0x7FF) & ~0x7FF;
    if (size > 0x4000) {
        i = 0;
        do {
            VSync(0);
            __asm__ volatile(".word 0x0001000D");
        } while (i == 0);
    }
    D_800B0E74 = D_800D21D0;
    size = LoadFile(buf, D_800D21D0);
    strcpy_(buf, name);
    strcat(buf, D_800B0730);
    LoadFile(buf, gHeapArea + size);
    if (D_800B0728 >= 0) {
        for (i = 0; i < 24; i++)
            SsUtKeyOffV(SsUtKeyOnV(i, D_800B0728, 0, 1, 0x2C, 0, 0, 0));
        for (i = 0; i < 8; i++)
            gSoundSlots[i].used = 0;
        SsVabClose(D_800B0728);
        D_800B0728 = -1;
    }
    D_800B0728 = SsVabOpenHead(D_800B0E74, -1);
    if (D_800B0728 >= 0 && SsVabTransBody(gHeapArea + size, D_800B0728) == D_800B0728)
        SsVabTransCompleted(1);
}

short KeyOnScaled(short a, short b, short c, short d, short e, short l, short r) {
    short vl, vr;
    vl = l * gSoundVolume >> 7;
    vr = r * gSoundVolume >> 7;
    if (vl > 160) vl = 160;
    if (vr > 160) vr = 160;
    return SsUtKeyOn(a, b, c, d, e, vl, vr);
}
