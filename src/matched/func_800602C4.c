#include "common.h"
/* PlayXaTrack - starts a CD-XA music track: picks file/channel from the track number, sets the CD mode,
 * pauses, sets the XA volume (CdMix), seeks and starts streaming (CdControl Setfilter/ReadS). */
typedef struct { u8 val0, val1, val2, val3; } CdlATV;
typedef struct { u8 minute, second, sector, track; } CdlLOC;
typedef struct { int lba; int size; int pad; } Track;
extern Track D_800ABF7C[];
extern u16 gMusicVolume, gSoundVolume;
int D_800B0734;
int D_800B0738;
short D_800B073C;
short D_800B073E;
u16 gMusicFlags;
int D_800B0D94;
extern int CdControlB(int, u8 *, u8 *);
extern int CdControlF(int, u8 *);
extern int CdMix(CdlATV *);
extern int CdControl(int, int, int);
extern void SsSetSerialVol(int, int, int);
extern int CdIntToPos(int, CdlLOC *);

void PlayXaTrack(int track) {
    CdlATV atv;
    u8 mode[8];
    CdlLOC loc;
    u8 filt[8];
    int chan;
    int lba;
    gMusicFlags = 0;
    if (track < 32) {
        chan = track & 7;
        D_800B0738 = track / 8;
    } else {
        chan = (track - 32) & 15;
        D_800B0738 = (track - 32) / 16 + 4;
    }
    if (D_800ABF7C[D_800B0738].size != 0) {
        mode[0] = 0xE8;
        CdControlB(0xE, mode, 0);
        CdControlF(9, 0);
        gMusicFlags |= 1;
        atv.val0 = atv.val2 = (track < 32) ? gMusicVolume : gSoundVolume;
        atv.val1 = 0;
        atv.val3 = 0;
        CdMix(&atv);
        CdControl(0xC, 0, 0);
        lba = D_800ABF7C[D_800B0738].lba;
        SsSetSerialVol(0, 0x7F, 0x7F);
        filt[0] = 1;
        filt[1] = chan;
        D_800B0D94 = chan;
        CdControlF(0xD, filt);
        CdIntToPos(lba, &loc);
        D_800B0734 = lba;
        CdControlF(0x1B, (u8 *)&loc);
        D_800B073E = 0x3C;
        D_800B073C = 0x3C;
    }
}
