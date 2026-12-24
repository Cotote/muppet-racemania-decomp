#include "common.h"
/* ReadFileRetry - CD file read with retry: repeats ReadFile until it returns > 0 and no CD error flag.
 * StartXaStream - (hidden) XA stream start: CdMix full volume, Setfilter (file 1, channel), seek, ReadS.
 * SetXaMode - (hidden) XA mode setup: Setmode 0xE8, Pause, playing flag.
 * XaReadyCallback - (hidden) XA end-of-track callback: on the end-marker sector of the playing channel, loops
 *                 the track (repeat) or stops and mutes. */
typedef struct { u8 val0, val1, val2, val3; } CdlATV;
typedef struct { u8 minute, second, sector, track; } CdlLOC;
typedef struct { int lba; int size; int pad; } Track;
typedef struct { u8 pad[0xC]; u16 fC; u16 fE; } Sector;
extern Track D_800ABF7C[];
extern u32 D_800D4220[];
int D_800B0E84;
int D_800B0D94;
int D_800B0734;
int D_800B0738;
int D_800B0758;
u16 gMusicFlags;
Sector *D_800B0770;
int D_800B0BF8;
int D_800B0EF0;
extern int ReadFile(char *, char *);
extern void SsSetSerialVol(int, int, int);
extern int CdControlF(int, u8 *);
extern int CdIntToPos(int, CdlLOC *);
extern int CdControlB(int, u8 *, u8 *);
extern int CdGetSector(u32 *, int);
extern int CdMix(CdlATV *);
extern int CdControl(int, int, int);

int ReadFileRetry(char *name, char *buf) {
    int r;
    D_800B0E84 = 0;
    do {
        r = ReadFile(name, buf);
    } while (r <= 0 || D_800B0E84 == 1);
    return r;
}

void StartXaStream(int chan, int lba) {
    CdlLOC loc;
    u8 filt[8];
    SsSetSerialVol(0, 0x7F, 0x7F);
    filt[0] = 1;
    filt[1] = chan;
    D_800B0D94 = chan;
    CdControlF(0xD, filt);
    CdIntToPos(lba, &loc);
    D_800B0734 = lba;
    CdControlF(0x1B, (u8 *)&loc);
}

void SetXaMode(void) {
    u8 mode[8];
    mode[0] = 0xE8;
    CdControlB(0xE, mode, 0);
    CdControlF(9, 0);
    gMusicFlags |= 1;
}

void XaReadyCallback(int intr) {
    CdlATV atv;
    CdlLOC loc;
    u8 filt[8];
    int chan;
    int lba;
    if ((short)(gMusicFlags | 1) == 1 && intr == 1) {
        CdGetSector(D_800D4220, 8);
        D_800B0BF8 = D_800B0770->fC;
        chan = (D_800B0770->fE & ~0x83FF) >> 10;   /* = bits 10-14; this mask spelling keeps the sra */
        D_800B0EF0 = chan;
        if (D_800B0BF8 == 0x160 && chan == D_800B0D94) {
            if (D_800B0758 == intr) {
                lba = D_800ABF7C[D_800B0738].lba;
                SsSetSerialVol(0, 0x7F, 0x7F);
                filt[0] = 1;
                filt[1] = chan;
                D_800B0D94 = chan;
                CdControlF(0xD, filt);
                CdIntToPos(lba, &loc);
                D_800B0734 = lba;
                CdControlF(0x1B, (u8 *)&loc);
            } else {
                atv.val0 = 0;
                atv.val1 = 0;
                atv.val2 = 0;
                atv.val3 = 0;
                CdMix(&atv);
                CdControl(0xB, 0, 0);
                CdControlF(9, 0);
                SsSetSerialVol(0, 0, 0);
                gMusicFlags = 0;
            }
        }
    }
}
