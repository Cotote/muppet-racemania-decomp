#include "common.h"
/* StartRace - starts a race: resets the screen, waits for the fade (three frames once the CD is
 * idle), loads the track and every subsystem, plays the intro, then picks the game state for the
 * mode (memory-card screen 30, credits 29, else the race) and resets the options grid; returns the
 * intro's result. */
typedef struct { u8 pad[6]; u16 flags; } Cell;
typedef struct { u8 a, b; } Col;
typedef struct { u8 pad[2]; u8 f2; u8 pad3[9]; } TrackInfo;
short gLoadingBar;
short D_800B0EAE;
extern short gFadeR, gFadeB, gFadeG, gFadeLevel;
extern short D_800B0814;
extern u8 gFadeDone;
extern int gTicks;
extern int D_800B0E50;
extern void *D_800D1C74;
extern void *D_800D1C5C;
extern int D_800D7CD8, D_800D7CDC, D_800C3068, D_800B0E68;
extern u8 *D_800D1C4C;
extern u8 D_800B0F1A;
extern int gCourse;
extern TrackInfo D_800ACB3C[];
extern short D_800B0CE0, D_800B0BD0;
extern u8 *gRandomBytes;
extern u8 D_8001F94C[];
extern s8 D_800B07FF, D_800B07FE;
extern s8 gCharacterGrid[5][5];
extern s8 D_800E038E[];
extern short gMode;
extern s8 D_800B074A, D_800B074B;
extern u8 D_800B0BD2;
extern short D_800B0E8A;
extern short D_800B0F60;
extern s8 gSplitScreen;
extern u8 D_800B07CA;
extern u8 gMenuCursor, D_800B0AD8;
extern u8 D_800B07F3;
extern s8 D_800B0E32, D_800B0E38;
extern short gEvent;
extern Cell gBestTimes[9][4];
extern u8 D_800E038C, D_800E038D;
extern Col D_800E02B0[4];
extern u8 D_800E0388[];
extern short D_800B080C;
extern short D_800B0740;
extern u8 D_800E37D8, D_800E37DC, D_800E37E3, D_800E37E4;
extern u8 D_800B0AD9;
extern int InitFrameBuffers(void);
extern int ShowNextPicture(void);
extern int SetSkyScroll(int, int);
extern int StartFade(int, int);
extern int DrawLoadingBar(void);
extern int WaitAndFlip(int);
extern int UpdateFade(void);
extern int LoadTrack(void);
extern int ReturnZero(void *);
extern int CheckTrackEdges(void);
extern int InitPickups(void);
extern int InitPadDecals(void);
extern int InitGateGrid(void);
extern int InitLevelObjects(void);
extern int CountWarps(void);
extern int InitLifts(void);
extern int InitPlatforms(void);
extern int InitWeather(void);
extern short WaitForStart(void);
extern int ClearParticles(void);
extern int ResetCheatInput(void);
extern int InitSession(void);

short StartRace(void) {
    short n;
    short ret;
    short i, j;
    u8 v;
    short t;

    gFadeB = 0;
    gFadeG = 0;
    gFadeR = 0;
    InitFrameBuffers();
    n = 0;
    ShowNextPicture();
    SetSkyScroll(0, -8);
    gFadeLevel = 0;
    StartFade(0x80, 8);
    gLoadingBar = 0;
    D_800B0EAE = 0;
    do {
        if (D_800B0814 == -2) {
            SetSkyScroll(0, -8);
            DrawLoadingBar();
        }
        WaitAndFlip(1);
        gTicks = 2;
        if (gFadeDone != 0)
            n++;
        UpdateFade();
    } while (gFadeDone == 0 || n < 3);
    LoadTrack();
    D_800B0E50 = ReturnZero(D_800D1C74);
    ReturnZero(D_800D1C5C);
    D_800D7CD8 = D_800C3068;
    D_800D7CDC = D_800B0E68;
    CheckTrackEdges();
    InitPickups();
    InitPadDecals();
    InitGateGrid();
    InitLevelObjects();
    CountWarps();
    InitLifts();
    InitPlatforms();
    InitWeather();
    v = 0;
    if (D_800D1C4C != 0)
        v = *D_800D1C4C;
    D_800B0F1A = v;
    D_800ACB3C[gCourse].f2 &= 0x7F;
    ret = WaitForStart();
    D_800B0CE0 = 0;
    D_800B0BD0 = 0;
    gRandomBytes = D_8001F94C;
    ClearParticles();
    if (gCourse == 30) {
        if (D_800B07FF != 0 && D_800B07FE != -1) {
            D_800B07FF = 0;
            for (i = 0; i < 5; i++) {
                for (j = 0; j < 5; j++) {
                    if (gCharacterGrid[i][j] == D_800B07FE) {
                        D_800E038E[0] = i;
                        D_800E038E[1] = j;
                    }
                }
            }
            gMode = 0xD;
            D_800B074A = -1;
            D_800B074B = 0x3C;
            D_800B0BD2 = 0;
        } else {
            gMode = 0x10;
            D_800B0E8A = 0;
            ResetCheatInput();
        }
        D_800B07FE = -1;
    } else if (gCourse == 29) {
        gMode = 0x15;
        D_800B0F60 = 0;
        gSplitScreen = 0;
        D_800B07CA = 0;
        D_800B0BD2 = 0;
        gMenuCursor = D_800B0AD8;
    } else {
        gMode = 0;
        gSplitScreen = 0;
        D_800B07CA = 0;
    }
    D_800B07F3 = 0;
    if (D_800B0E32 != -1 && D_800B0E38 != -1 && (u16)gEvent < 2 &&
        (gBestTimes[D_800B0E38][D_800B0E32].flags & 3) != 3) {
        D_800E038C = 3;
        D_800E038D = 3;
    }
    for (i = 0; i < 4; i++) {
        if ((D_800E02B0[i].a & 3) != 3)
            D_800E0388[i] = 3;
    }
    t = D_800B080C;
    if (t != -1)
        gMode = t;
    D_800B080C = -1;
    D_800B0740 = -1;
    D_800E37D8 = 0;
    D_800E37DC = 0;
    D_800E37E3 = 0;
    D_800E37E4 = 0;
    D_800B0AD9 = 0;
    InitSession();
    return ret;
}
