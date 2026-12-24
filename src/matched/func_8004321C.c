#include "names.h"
void BuildDepthTables(int);
void InitGraphics(void);
void StartPads(void);
void InitScreenOffset(int, int);
void LoadSoundBank(void *);
void InitSound(void);
void InitCd(void);
void FindMusicFiles(void);
void ResetGraph(int);
void SetDispMask(int);
void ResetCallback(void);
extern char D_80022664[];
extern short gMusicVolume;
short D_800B0BD4;
extern short gSoundVolume;

void InitSystem(void) {
    ResetCallback();
    ResetGraph(0);
    SetDispMask(0);
    gMusicVolume = 150;
    gSoundVolume = 128;
    InitSound();
    InitCd();
    StartPads();
    InitScreenOffset(0, 0);
    InitGraphics();
    FindMusicFiles();
    LoadSoundBank(D_80022664);
    D_800B0BD4 = 0;
    BuildDepthTables(0x680);
}
