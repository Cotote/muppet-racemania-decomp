#include "names.h"
void CdInit(void);
void CdControlB(int, char *, int);
void CdSetDebug(int);
void CdMix(unsigned char *);
void CdControl(int, int, int);
void EnterCriticalSection(void);
int OpenEvent(unsigned int, int, int, void (*)(void));
void EnableEvent(int);
void ExitCriticalSection(void);
void OnCdEvent(void);
short gMusicFlags;
extern short gMusicVolume;
int D_800B0BF0;

void InitCd(void) {
    char mode;

    CdInit();
    mode = 5;
    CdControlB(14, &mode, 0);
    CdSetDebug(0);
    {
        unsigned char attr[4];

        attr[1] = 0;
        attr[3] = 0;
        attr[0] = gMusicVolume;
        attr[2] = gMusicVolume;
        CdMix(attr);
    }
    CdControl(12, 0, 0);
    CdControl(11, 0, 0);
    EnterCriticalSection();
    D_800B0BF0 = OpenEvent(0xF0000003, 0x8000, 0x1000, OnCdEvent);
    EnableEvent(D_800B0BF0);
    ExitCriticalSection();
    gMusicFlags = 0;
}
