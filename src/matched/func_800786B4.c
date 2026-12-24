#include "common.h"
/* MainLoop - the game's main loop: one-time init, then forever: menu/front-end (SetEventFromCourse), pending
 * unlock events (D_800B0804 chain 0x1E -> 0x1C -> 0x1D), then the race loop (vsync wait, frame time in
 * gTicks, update + draw) until the race ends; saves progress and picks the next mode/course. */
typedef struct { u16 flags; u8 pad2; s8 f3; u8 pad4[8]; } CourseInfo;
typedef struct { int a, b, c, d; } Cfg4;
extern Cfg4 D_800D7890;
extern s8 gMusicSetting, D_800E0391;
extern short gMusicLevels[], gSoundLevels[];
extern u8 D_800E0396, D_800E0397;
extern int gFrameCount;
extern short D_800B0CE0;
extern u8 D_800B0BD2;
extern s8 D_800B0804;
extern int gCourse;
extern u8 D_800B0B28, D_800B0C18, D_800B0B29, D_800B0C19;
extern s8 D_800B07EA;
extern s8 D_800B0E32, D_800B0E38;
extern u16 gCourseFlags[9][4][4];
extern CourseInfo D_800ACB3A[];
extern s8 gCourseGrid[9][4];
extern short D_800B0DAA, gPadHeld, D_800B0BAE, gPadPrev, D_800B0BD0;
extern int gTicks;
extern short D_800B0814;
extern volatile int gVSyncCount;
extern volatile int gFlipReady;
extern short gFadeLevel;
extern u8 gFadeDone;
extern s8 D_800B07CB, D_800B07CC, D_800B07CE;
extern u8 gBestTimes[], gSavedTimes[];
extern short gSaveDataSize;
extern u8 gStatusChanged;
extern s8 D_800B0800;
extern short D_800B07E4, D_800B0AF4, D_800B0F10, gMode;
extern void __main(void);
extern void InitSystem(Cfg4 *);
extern void InitVehicleTable(void);
extern void ResetSaveData(void);
extern void InitViewRects(void);
extern void SetVolumes(int, int);
extern void InitScreenOffset(int, int);
extern void ShowPicture(int, int);
extern void RunMemoryCardScreen(void);
extern void SetEventFromCourse(void);
extern void PlayMovie(int);
extern short StartRace(int);
extern void StartFade(int, int);
extern void EnterCriticalSection(void);
extern void ExitCriticalSection(void);
extern void PickTournamentScreen(void);
extern void UpdateMenu(void);
extern void UpdateRace(void);
extern void UpdateRaceClock(void);
extern void SetPadMotor(int, int);
extern int memcmp(void *, void *, int);
extern void CheckUnlocks(void);
extern void StopMusic(void);
extern void InitSession(void);
extern void StopAllVoices(void);
extern void PauseMusic(void);
extern void ShutdownSystem(void);

int MainLoop(void) {
    short ev;
    short n;
    short f10;
    s8 e;

    __main();
    D_800D7890.a = 0;
    D_800D7890.b = -1;
    D_800D7890.c = 2;
    D_800D7890.d = 0;
    D_800D7890.a = 0;
    D_800D7890.c = 2;
    D_800D7890.b = -1;
    D_800D7890.d = 0;
    D_800D7890.b = -60;
    InitSystem(&D_800D7890);
    InitVehicleTable();
    ResetSaveData();
    InitViewRects();
    SetVolumes(gMusicLevels[gMusicSetting], gSoundLevels[D_800E0391]);
    D_800E0396 = 8;
    gFrameCount = 0;
    D_800B0CE0 = 0;
    D_800E0397 = 2;
    InitScreenOffset(8, 2);
    D_800B0BD2 = 0;
    ShowPicture(-5, 5);
    D_800B0804 = 0x1C;
    gCourse = 0x1E;
    D_800B0B28 = 6;
    D_800B0C18 = 5;
    D_800B0B29 = 0;
    D_800B0C19 = 0;
menu:
    if (gCourse == 10) {
        RunMemoryCardScreen();
        gCourse = D_800B07EA;
    }
    SetEventFromCourse();
    if (D_800B0804 == -1 && D_800B0E32 != -1 && D_800B0E38 != -1 && (gCourseFlags[D_800B0E38][D_800B0E32][0] & 1)
        && !(D_800ACB3A[gCourse].flags & 0x800)) {
        ev = D_800ACB3A[gCourseGrid[D_800B0E38][D_800B0E32]].f3;
        if (ev != -1) D_800B0804 = ev;
        D_800ACB3A[gCourse].flags |= 0x800;
    }
    e = D_800B0804;
    ev = e;
    if (e != -1) {
        do {
            PlayMovie(e);
            ev = D_800B0804;
            if (D_800B0804 == 0x1E) D_800B0804 = 0x1C;
            else if (D_800B0804 == 0x1C) D_800B0804 = 0x1D;
            else D_800B0804 = -1;
            e = D_800B0804;
        } while (e != -1);
    }
    if (ev == 0x1D) {
        ShowPicture(-7, 5);
        ShowPicture(-8, 5);
    }
    if (StartRace(gCourse) == 0) {
        D_800B0DAA = 0;
        gPadHeld = 0;
        D_800B0BAE = 0;
        gPadPrev = 0;
        D_800B0BD0 = 0;
        gTicks = 0;
        D_800B0CE0 = 0;
    race:
        if (D_800B0814 != -4) {
            StartFade(0x80, 8);
            n = 0;
            do {
                goto wt;
                do { ExitCriticalSection(); wt: EnterCriticalSection(); } while (gVSyncCount < 2);
                gTicks = gVSyncCount;
                if (gTicks >= 5) gTicks = 4;
                gVSyncCount = 0;
                ExitCriticalSection();
                { int one = 1; gFlipReady = one; do ; while (gFlipReady == one); }
                PickTournamentScreen();
                if (D_800B0BD0 != 0) UpdateMenu();
                else UpdateRace();
                UpdateRaceClock();
                if (gFadeLevel == 0) n++;
            } while (gFadeDone == 0 || D_800B0CE0 == 0 || n < 3);
            if (D_800B0814 != -4) {
                D_800B07CB = 0;
                D_800B07CC = 0;
                D_800B07CE = 0;
                SetPadMotor(0, 0);
                SetPadMotor(1, 0);
                if (memcmp(gBestTimes, gSavedTimes, gSaveDataSize) != 0) gStatusChanged = 1;
                CheckUnlocks();
                if (D_800B0800 != -1) {
                    if (D_800B07E4 == 0) D_800B0AF4 = D_800B0800;
                    D_800B0800 = -1;
                }
                if (D_800B0BD0 != 0 || D_800B0AF4 != -1) {
                    StopMusic();
                    if (D_800B0AF4 != -1) {
                        gCourse = D_800B0AF4;
                        goto menu;
                    }
                }
                f10 = D_800B0F10;
                if (f10 != -1) {
                    D_800B0CE0 = 0;
                    gMode = f10;
                    InitSession();
                    goto race;
                }
                StopAllVoices();
                if (D_800B0CE0 != 2) PauseMusic();
                gCourse = (D_800B0AF4 != f10) ? D_800B0AF4 : 0x1E;
                goto menu;
            }
        }
    }
    StopMusic();
    SetPadMotor(0, 0);
    SetPadMotor(1, 0);
    ShutdownSystem();
    return 0;
}
