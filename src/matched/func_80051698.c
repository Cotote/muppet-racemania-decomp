#include "names.h"
/* verify-rodata: 0x80022AA4 */
/* DrawFrontEnd - front-end / HUD overlay state machine (44116 bytes, one function).
 * Header: 2-player "press start" prompts, HUD fade bars, char/track select (D_800B07CB),
 * 2-player options (D_800B07CC), records screen (D_800B07CE -> DrawRecordsScreen); then
 * switch(state) over 100 states (jtbl_80022AA4): 21 credits/menu, 99 pause menu (jtbl_80022C34),
 * 18, 1, 2, 3/7/20, 11, 0 options pages (jtbl_80022C6C), 10, 17 results tables,
 * 15 attract/demo (jtbl_80022CA4, jtbl_80022CC4); common tail draws the fade bars.
 * Rodata: the five jump tables are emitted with .align 3 (8 bytes), which gives the trailing
 * 0 words after C34, C6C and CA4 in the original.
 *
 * verify: EXACT DrawFrontEnd: all 44116 bytes identical at 0x80051698, plus 572 bytes of rodata at 0x80022AA4
 * (python3 tools/verify.py src/matched/DrawFrontEnd.c DrawFrontEnd -G8 --asG 0 --rodata 0x80022AA4)
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct { char c[2]; } Str2;
typedef struct { char c[12]; } Str12;
typedef struct { char *name; int unk4; } NameEnt;
typedef struct { int time; u8 unk4; u8 unk5; short flags; } Record;
typedef struct { char *s; s8 kind; u8 pad[2]; s8 end; } Line;

void HeapStats(int *, int *);
void AddDrawMode(void);
void DrawRect(int, int, int, int, int, int, int);
void DrawRectBlend(short, short, short, short, int, int, int, int);
void DrawSprite(int, int, int, int, int, int, int, int, int, int, int, int);
void DrawSpriteRotated(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
void DrawTriangle(int, int, int, int, int, int, int, int);
void DrawText(char *s, int x, int y, int a3, int a4, int a5, int a6);
void DrawProgressBar(void);
void DrawMiniMap(void);
void DrawFinalLapText(short, short, short);
void DrawPrompt(short, short, short);
void DrawRecordsScreen(void);
void DrawBattleScores(int);
void DrawRacerHud(void *);
void DrawOptionsText(int);
void DrawRaceClock(void);
void DrawModeTitle(void);
void DrawRating(int, int, int, int, int);
void strcat(char *, char *);
int strcmp(char *, char *);
void strcpy_(char *, char *);
int sprintf(char *, char *, ...);

char *D_800B0158, *D_800B01C4, *D_800B01D0, *D_800B01DC, *txtLap, *txtLaps, *txtDemo, *txtPressStart;
char *txtController, *txtJump, *txtBrake, *txtConfiguration, *txtVibration, *txtPaused, *txtMusicVolume, *txtSoundVolume;
char *txtContinue, *txtRetire, *txtRestart, *txtAdjustSound, *txtQuitTournament, *txtYes, *txtNo, *txtTournamentChampion;
char *txtPoints, *txtReady, *txtBestTime, *txtBestLap, *txt1PlayerRace, *txt2PlayerRace, *txt1PlayerBattle, *txt2PlayerBattle;
char *txt1PlayerBattleRace, *txt2PlayerBattleRace, *txt1PlayerStuntTrial, *txt2PlayerStuntRace, *txtSecrets, *txtGameMenu, *txtReverseRace, *txtPlayMovie;
char *txtDogfight, *txtBossChallenge, *txtDoozerBattle, *txtBattleAsBoss, *txtChickenChase, *txtReverse, *txtTournament, *txtAdventure;
char *txtStartTieBreaker, *txtStartRace, *txtStartBattle, *txtRacePoints, *txtBattlePoints, *txtTournamentPoints, *txtFinalTable, *txtTheEnd;
char *txtMeetTheMuppets, *txtSelectCourse, *txtChangeCourse, *txtGameStatus, *txtOptions, *txtSetControllers, *txtAdjustScreen, *txtMemoryCard;
char *txt1Player, *txt2Players, *txtRace, *txtRaces, *txtBattle, *txtBattles, *txtBattleRace, *txtAfter;
char *txtCanYouGetNPoints, *txtInsertController, *txtInController, *txtPort, *txtTestDrive, *txtMusic, *txtStunt, *txtRaceA;
char *txtRaceB, *txtReverseBattleRace, *txtMuppetsAndVehicles, *txtStudio, *txtArches, *txtFraggleRock, *txtEndCourses, *txtReset;
char *txtBackToMainMenu, *txtBackToCredits, *txtGameStatusChangedSaveGame, *txtNewGame, *txtPlayer1, *txtPlayer2, *txtNotCollected, *txtNotWon;
char *txtAlreadyPicked;

extern char D_800AFF3C[];
s8 D_800B061F;
short D_800B0620;
short D_800B0622;
short D_800B063C;
short D_800B063E;
short D_800B0688;
short D_800B068A;
char gTextR;
char gTextG;
char gTextB;
short D_800B06AE;
short D_800B06B0;
short D_800B0B22;
short D_800B0B4C;
short D_800B0C6A;
short D_800B0D60;
short D_800B0D8E;
s8 gSplitScreen;
int gNumProfileMarks;

extern char D_800226B8[];
extern char D_800226D0[];
extern char D_800226E0[];
extern char D_800226EC[];
extern short gSinTable[];
extern char *D_800AB0C0[];
extern char *D_800AB0DC[][3];
extern NameEnt D_800AB124[];
extern NameEnt D_800AB128[];
extern char *D_800AB2A4[];
extern char *D_800AB2C4;
extern char *D_800AB364[][4];
extern char *D_800AB3D4[][4];
extern NameEnt D_800AB3F8[];
extern char *D_800AB468[];
extern Line D_800AB488[];
extern s8 D_800AB48C[];
extern s8 D_800AB48F[];
extern s8 gCourseGrid[][4];
extern s8 gCharacterGrid[][5];
extern u8 D_800AC6A4[];
extern u8 D_800AC6C0[];
extern u8 D_800ACDB1[];
extern u8 D_800ACDB2[];
extern u8 D_800ACDB3[];
extern char D_800B02AC[];
extern char D_800B02B4[];
extern short D_800B0640[];
extern char D_800B06D0[];
extern char D_800B06D8[];
extern char D_800B06E4[];
extern char D_800B06EC[];
extern char D_800B06F4[];
extern char D_800B06FC[];
extern char D_800B0704[];
extern char D_800B0708[];
extern char D_800B070C[];
extern char D_800B0710[];
extern char D_800B0718[];
extern char D_800B0720[];
extern s8 D_800B07AB;
extern s8 D_800B07CB;
extern s8 D_800B07CC;
extern s8 D_800B07CD;
extern s8 D_800B07CE;
extern int D_800B07D0;
extern int D_800B07D4;
extern short D_800B07D8;
extern s8 gStatusChanged;
extern u16 gModeFlags;
extern s8 D_800B07ED;
extern s8 D_800B07F0;
extern s8 D_800B07F1;
extern s8 D_800B07F2;
extern s8 D_800B07F3;
extern short D_800B07F8;
extern s8 D_800B080F;
extern s8 D_800B0811;
extern short D_800B0A64;
extern int D_800B0AF0;
extern u8 D_800B0B28[];
extern short gEvent;
extern short D_800B0BD0;
extern u8 D_800B0BD2;
extern short D_800B0C10;
extern s8 D_800B0C5A[];
extern int gCountdown;
extern s8 D_800B0CBB[];
extern short D_800B0CC8;
extern short D_800B0CE2;
extern short D_800B0CE4;
extern int D_800B0D18;
extern s8 D_800B0D44;
extern short gMode;
extern s8 D_800B0D48;
extern int gFrameCount;
extern int D_800B0D98;
extern s8 D_800B0DCE[];
extern s8 D_800B0DD4[];
extern short D_800B0DEC;
extern short D_800B0DEE;
extern short gNumRacers;
extern char gMenuCursor[4];
extern char D_800B0E25[3];
extern short gNumCameras;
extern s8 D_800B0E30;
extern s8 D_800B0E31;
extern s8 D_800B0E32;
extern s8 D_800B0E38;
extern short D_800B0E78;
extern short D_800B0E8A;
extern short D_800B0EA2;
extern u8 D_800B0EBE;
extern s8 D_800B0F12;
extern short D_800B0F2C;
extern short D_800B0F30;
extern short D_800B0F60;
extern u8 gFadeDone;
extern int gCourse;
extern u8 D_800C1DEE;
extern u8 D_800C1DEF;
extern u8 D_800C1E00[];
extern u8 D_800C1E08[];
extern u8 D_800C1E09[];
extern u8 D_800C1E0A[];
extern u8 D_800C1E0B[];
extern u8 D_800C1E0C[];
extern u8 D_800C1E30[];
extern u8 D_800C1E48;
extern u8 D_800C1E4C;
typedef struct { u8 pad[0x4D7]; s8 pos; u8 pad2[0x504 - 0x4D8]; } Racer;
extern Racer gRacers[];
extern u8 D_800C3559[];
extern u8 D_800C355A;
extern int gRankOrder[][2];
extern char gTextBuf[];
extern short D_800DFEF0[2];
extern short D_800DFEF4;
extern short D_800DFEF6;
extern short D_800DFEF8[2];
extern Record gBestTimes[][4];
extern u16 gCourseFlags[];
extern u8 D_800E02B1[];
extern u8 D_800E02B9;
extern int D_800E02BC;
extern int gVehicleUnlocks[][2];
extern u8 D_800E038C;
extern u8 D_800E038D;
extern int D_800E3374[];
extern int D_800E3378;

#define BUF gTextBuf
#define CPY(d, s) (*(Str2 *)(d) = *(Str2 *)(s))
#define RSIN(i) gSinTable[i]

#define SETCOL(r, g, b) (gTextR = (r), gTextG = (g), gTextB = (b))
#define RESET_ITEM() \
    gTextR = gTextG = gTextB = 0x80; D_800B06AE = 0x60; D_800B06B0 = -1

/* blinking menu item: str, x, y, item number n, player p (selection = gMenuCursor[p*2]) */
#define ITEM(str, x, y, n, p) { \
    char *s_ = (str); u8 p_ = (p); \
    if (strcmp(s_, txtGameStatusChangedSaveGame) != 0 || gFrameCount % 30 < 15) { \
        short f_, c_; \
        if ((n) == (s8)gMenuCursor[p_ * 2]) { \
            gTextR = gTextG = gTextB = RSIN((D_800B07D4 & 0x1F) << 7) / 512 - 33; \
            f_ = 0; c_ = 0; \
        } else { f_ = 1; c_ = 2; } \
        if (D_800B06B0 != -1) f_ = D_800B06B0; \
        DrawText(s_, x, y, 0, c_, f_, D_800B06AE); \
    } \
    y += 16; n++; RESET_ITEM(); }
#define ITEMB(x, y, n, p) { \
    u8 p_ = (p); \
    if (strcmp(BUF, txtGameStatusChangedSaveGame) != 0 || gFrameCount % 30 < 15) { \
        short f_, c_; \
        if ((n) == (s8)gMenuCursor[p_ * 2]) { \
            gTextR = gTextG = gTextB = RSIN((D_800B07D4 & 0x1F) << 7) / 512 - 33; \
            f_ = 0; c_ = 0; \
        } else { f_ = 1; c_ = 2; } \
        if (D_800B06B0 != -1) f_ = D_800B06B0; \
        DrawText(BUF, x, y, 0, c_, f_, D_800B06AE); \
    } \
    y += 16; n++; RESET_ITEM(); }
#define CLIP_ON() (D_800B0688 = D_800DFEF0[0], D_800B068A = 0xEF - D_800DFEF4)
#define CLIP_OFF() (D_800B0688 = 0, D_800B068A = 0xEF)
#define PAUSEMSG(tm) { \
    h = (tm); \
    if (D_800B0BD2 != 0 && gCourse != 30) { \
        DrawText(txtDemo, 0x100, 0x1E, 0, 1, 6, 0x60); \
    } \
    if (h % 60 < 45 && (gFadeDone != 0 || D_800B0EBE != 0)) { \
        DrawText(txtPressStart, 0x100, (gSplitScreen != 0 && D_800B0BD2 == 0) ? 0x78 : 0xD2, 0, 0, 4, 0x60); \
    } }
#define PAUSEMSG2(tm) { \
    h = (tm); \
    if (gCourse != 30) { \
        DrawText(txtDemo, 0x100, 0x1E, 0, 1, 6, 0x60); \
    } \
    if (h % 60 < 45 && (gFadeDone != 0 || D_800B0EBE != 0)) { \
        DrawText(txtPressStart, 0x100, (gSplitScreen != 0 && D_800B0BD2 == 0) ? 0x78 : 0xD2, 0, 0, 4, 0x60); \
    } }
#define REC gBestTimes[D_800B0E38][D_800B0E32]
#define SUFFIX(dst, cup, k) \
    if ((short)(cup) < 6) { \
        if ((short)(k) == 0) dst = txtRaceA; \
        else if ((short)(k) == 1) dst = txtRaceB; \
        else if ((short)(k) == 2) dst = txtBattle; \
        else dst = txtStunt; \
    } else { \
        if ((short)(k) == 0 || (short)(k) == 2) dst = txtRace; \
        else if ((short)(k) == 1) dst = txtBattle; \
        else dst = txtBattleRace; \
    }


void DrawFrontEnd(void) {
    int sp40;
    int sp44;
    short sp48;
    short sp50;
    short state;
    s8 flags;
    u8 sp60;
    short sp68;
    int pi, pj;
    short i;
    short j;
    short x;
    short y;
    short y0;
    short n;
    char *msg;
    int have;
    short trk;
    short chr;
    s8 *p370;
    int o378;
    s8 *p380;
    short s;
    u8 r, g, b;
    int h;
    s8 scroll;
    int t;
    short yy;
    int c;
    int sub;
    short cup, w;
    short col, f, id;
    int page;
    s8 all;
    int pos;
    u8 who;
    short k;
    short fl;
    char *str;
    short yb, top, d, yc;

    state = gMode;
    if (gCourse == 30) {
        state = 15;
    } else if (D_800B0BD0 != 0) {
        state = 99;
    }
    sp60 = 0;
    sp68 = 999;
    h = D_800E3374[gNumProfileMarks] - D_800E3378;
    flags = D_800B063C == 3;
    D_800B0D18 = h;
    if (D_800B063E == 3) {
        flags |= 2;
    }
    y0 = 120;
    for (pi = 0; pi < 2; pi++) {
        t = 1 << pi;
        if ((flags >> pi) & 1) {
            if (D_800B0CBB[(pi + 1)] != -1) {
                x = 0x180;
                if (pi == 0) {
                    x = 0x80;
                }
                DrawText(txtInsertController, x, y0 - 15, 0, 2, 4, 0x60);
                DrawText(txtInController, x, y0, 0, 2, 4, 0x60);
                sprintf(BUF, D_800B06EC, txtPort, (pi + 1));
                DrawText(BUF, x, y0 + 15, 0, 2, 4, 0x60);
            } else {
                flags ^= t;
            }
        }
    }
    if (flags == 0) {
        if (D_800B0BD0 == 0 && D_800B0BD2 == 0 && gNumRacers != 0 && gMode != 18) {
            if (gCourse != 30 || gMode == 14) {
                for (pi = 0; pi < gNumCameras; pi++) {
                    DrawRacerHud(&gRacers[pi]);
                }
            }
        }
        if (gCourse == 30 && gMode != 16) {
            if (gMode != 14 && (u16)(gMode - 12) >= 2) {
                DrawFinalLapText(0x100, 0xD2, 0);
            }
            DrawPrompt(0x100, 0x1E, 0);
        }
        if (D_800B0BD2 == 0 && D_800B0BD0 == 0 && gCountdown < D_800B07F8 && gCourse != 30 &&
            gMode != 10 && gMode != 17 && gMode != 0 && gMode != 18 && gCountdown == 0) {
            if (gEvent == 3) {
                if (D_800B0CC8 != 0) {
                    sp60 = 30;
                    if (gSplitScreen == 1) {
                        sp60 = 120;
                    }
                }
            } else {
                DrawMiniMap();
            }
        }
        if (flags == 0 && sp60 != 0 && gCountdown == 0) {
            DrawProgressBar();
        }
    }
    pi = 30;
    if (gSplitScreen == 1) {
        pi = 15;
        n = 30;
        trk = 15;
    } else {
        n = 0;
        trk = 30;
    }
    t = D_800B07D8;
    D_800DFEF0[0] = pi * t / 60;
    D_800DFEF6 = pi;
    D_800DFEF8[0] = n;
    D_800DFEF8[1] = trk;
    D_800DFEF0[1] = n * t / 60;
    D_800DFEF4 = trk * t / 60;
    if (D_800B0BD0 != 0 && D_800B0E78 == 3 && flags == 0) {
        strcpy_(BUF, D_800AB2A4[D_800C3559[0]]);
        DrawText(BUF, 0x1E0, 0xF0 - D_800DFEF4, 8, 1, 5, 0x60);
    }
    if (D_800B07CB != 0) {
        int m;
        x = 0x80;
        if (D_800B07CB == 1) {
            x = 0x100;
        }
        for (pi = 0; pi < D_800B07CB; pi++, x += 0x100) {
            if (D_800B07CB != 2 || D_800B0DCE[pi] != 0 || D_800B0DCE[(pi + 1) & 1] == 0) {
                DrawPrompt(x, 0x1E, 0);
            }
            if (D_800B0DCE[pi] == 0) {
                DrawFinalLapText(x, 0xD2, 0);
            }
            msg = 0;
            trk = (s8)D_800AC6C0[(s8)D_800B0E25[pi << 1]];
            n = (s8)D_800AC6A4[(s8)gMenuCursor[pi << 1]];
            have = D_800E02BC & (1 << n);
            if (D_800B0DCE[pi] == 0) {
                if (!have) {
                    msg = txtNotCollected;
                    CPY(BUF, D_800AFF3C);
                } else {
                    strcpy_(BUF, D_800AB128[n].name);
                    if (D_800B0DCE[(pi + 1) & 1] != 0 && D_800B0B28[(pi + 1) & 1] == n) {
                        msg = txtAlreadyPicked;
                    }
                }
                DrawText(BUF, x, 0x3C, 1, 2, 4, msg == txtAlreadyPicked ? 0 : 0x60);
                if (!(gModeFlags & 0x80)) {
                    m = gVehicleUnlocks[n][trk / 32] & (1 << (trk & 0x1F));
                    if (!m) {
                        if (have && msg == 0) {
                            msg = txtNotWon;
                        }
                        CPY(BUF, D_800AFF3C);
                    } else {
                        strcpy_(BUF, have ? D_800AB2A4[trk] : D_800AFF3C);
                    }
                } else {
                    strcpy_(BUF, D_800AB2C4);
                }
                DrawText(BUF, x, 0xB4, 4, 2, 4, msg == txtAlreadyPicked ? 0 : 0x60);
            } else {
                DrawText(pi == 0 ? txtPlayer1 : txtPlayer2, x, 0x78, 4, 1, 6, 0x60);
                DrawText(txtReady, x, 0x78, 1, 1, 5, 0x60);
            }
            if (D_800B0DCE[pi] == 0) {
                s = (RSIN((D_800B07D4 & 0xF) << 8) / 4096 + 9) / 2;
                scroll = 0;
                for (j = 0; j < 25; j++) {
                    m = D_800E02BC & (1 << (s8)D_800AC6A4[j]);
                    if (m) {
                        if (j < (s8)gMenuCursor[pi << 1]) {
                            scroll |= 1;
                        } else if ((s8)gMenuCursor[pi << 1] < j) {
                            scroll |= 2;
                        }
                    }
                }
                if ((s8)gMenuCursor[pi << 1] > 0) {
                    DrawTriangle(x, 0x32, 0, (scroll & 1) ? 0 : 0xFF, (scroll & 1) ? 0xFF : 0, 0, s, s);
                }
                if ((s8)gMenuCursor[pi << 1] < 24) {
                    DrawTriangle(x, 0x50, 0x800, (scroll & 2) ? 0 : 0xFF, (scroll & 2) ? 0xFF : 0, 0, s, s);
                }
                if (!(gModeFlags & 0x80)) {
                    scroll = 0;
                    if (have) {
                        for (j = 0; j < 25; j++) {
                            m = gVehicleUnlocks[n][(s8)D_800AC6C0[j] / 32] & (1 << ((s8)D_800AC6C0[j] & 0x1F));
                            if (m) {
                                if (j < (s8)D_800B0E25[pi << 1]) {
                                    scroll |= 1;
                                } else if ((s8)D_800B0E25[pi << 1] < j) {
                                    scroll |= 2;
                                }
                            }
                        }
                    }
                    if ((s8)D_800B0E25[pi << 1] > 0) {
                        DrawTriangle(x - D_800B0B22 / 2 - 16, 0xAE, 0xC00, (scroll & 1) ? 0 : 0xFF, (scroll & 1) ? 0xFF : 0, 0, s, s);
                    }
                    if ((s8)D_800B0E25[pi << 1] < 24) {
                        DrawTriangle(x + D_800B0B22 / 2 + 16, 0xAE, 0x400, (scroll & 2) ? 0 : 0xFF, (scroll & 2) ? 0xFF : 0, 0, s, s);
                    }
                }
                if (msg != 0 && D_800B07D4 % 30 < 15) {
                    t = 0xFF;
                    if (msg == txtNotCollected) {
                        pj = 0x7F;
                        h = 0;
                    } else {
                        pj = 0;
                        if (msg == txtNotWon) {
                            t = 0;
                            pj = 0xFF;
                        }
                        h = 0xFF;
                    }
                    SETCOL(t, pj, h);
                    DrawText(msg, x, 0x78, 1, 2, 7, 0x60);
                    strcpy_(BUF, msg != txtNotWon ? D_800B01D0 : D_800B01DC);
                    SETCOL(t, pj, h);
                    DrawText(BUF, x, 0x78, 4, 2, 7, 0x60);
                }
            }
        }
    } else if (D_800B07CC != 0) {
        x = 0x80;
        for (pi = 0; pi < 2; pi++, x += 0x100) {
            if (!((flags >> pi) & 1)) {
                sprintf(BUF, D_800B06EC, txtController, pi + 1);
                y = 0x78;
                DrawText(BUF, x, 0x4B, 0, 2, 4, 0x60);
                sprintf(BUF, D_800B06F4, D_800B0DD4[pi] == 0 ? txtJump : txtBrake);
                SETCOL(0xDC, 0x60, 0xBC);
                DrawText(BUF, x, y - 9, 0, 0, 0, 0x60);
                sprintf(BUF, D_800B06FC, D_800B0DD4[pi] == 1 ? txtJump : txtBrake);
                SETCOL(0xDC, 0x50, 0x28);
                DrawText(BUF, x, y + 9, 0, 0, 0, 0x60);
                y = 0x9D;
                n = 0;
                sprintf(BUF, D_800B06D8, txtConfiguration, D_800B0DD4[pi] == 0 ? D_800B0704 : D_800B0708);
                ITEMB(x, y, n, pi);
                if (D_800B0640[pi] != 7) {
                    D_800B06AE = 0;
                }
                sprintf(BUF, D_800B06D8, txtVibration, (D_800B0640[pi] != 7 || D_800B0C5A[pi] == 0) ? D_800B02B4 : D_800B02AC);
                ITEMB(x, y, n, pi);
                DrawFinalLapText(0x100, 0xD2, 0);
                DrawPrompt(0x100, 0x1E, 0);
            }
        }
    } else if (D_800B07CE != 0) {
        if (flags == 0) {
            DrawRecordsScreen();
            if (D_800B0BD0 != 0 && D_800B07D0 % 60 < 45) {
                DrawText(txtPaused, 0x1E0, 0x1E, 8, 0, 4, 0x60);
            }
            DrawRectBlend(0, 0, 0x200, 0xF0, 0, 0, 0, 0);
        }
    } else if (flags == 0) {
        switch (state) {
        case 21:
            if (D_800B061F == 0) {
                D_800B0620 = D_800B0622 = 0;
                if (D_800AB488[0].end == 0) {
                    do {
                        if (D_800AB488[D_800B0620].kind == 2) {
                            D_800B0622 += 12;
                        } else if (D_800AB488[D_800B0620].kind == 1) {
                            D_800B0622 += 24;
                        } else {
                            D_800B0622 += 16;
                        }
                        D_800B0622 += 3;
                        D_800B0620++;
                    } while (D_800AB488[D_800B0620].end == 0);
                }
                D_800B061F = 1;
            }
            h = D_800B0622 + 240;
            t = gFrameCount / (h * 2);
            if (t == 0) {
                sp50 = 240 - gFrameCount / 2;
                scroll = 1;
            } else {
                scroll = 0;
            }
            x = 0x100;
            n = 0;
            y = 120 - (D_800B07AB - 1) * 8;
            switch (D_800B0F60) {
            case 0:
                if (!scroll && gFrameCount >= (t = (h + 30) / 30 * 60)) {
                    PAUSEMSG(gFrameCount);
                }
                break;
            case 1:
                DrawPrompt(0x100, 0x1E, 0);
                DrawFinalLapText(0x100, 0xD2, 0);
                CLIP_ON();
                for (trk = 0; trk < 2; trk++) {
                    if (trk == 0) {
                        t = D_800E02B9 & 1;
                    } else {
                        t = D_800E02B9 & 2;
                    }
                    for (have = 0; have < 3; have++) {
                        if (t) {
                            strcpy_(BUF, D_800AB3D4[trk][have]);
                            if (trk * 3 + have == (s8)gMenuCursor[0]) {
                                strcat(BUF, D_800B070C);
                                strcat(BUF, trk == 0 ? txtRace : txtBattle);
                            }
                        } else {
                            CPY(BUF, D_800AFF3C);
                        }
ITEMB(x, y, n, 0);

                    }
                }
                SETCOL(0xFF, 0x1F, 0x1F);
                ITEM(txtBackToMainMenu, x, y, n, 0);
                CLIP_OFF();
                break;
            }
            if (scroll) {
                y = sp50;
                CLIP_ON();
                for (pi = 0; pi < D_800B0620; pi++) {
                    state = D_800B0F60 == 0 ? 0x60 : 0;
                    if (D_800AB488[pi].s != 0) {
                        if (strcmp(D_800AB488[pi].s, D_800AFF3C) == 0 && (s8)D_800E02B9 == 3) {
                            sp68 = y;
                            if (D_800AB488[pi].kind == 2) {
                                sp68 += 6;
                            } else if (D_800AB488[pi].kind == 1) {
                                sp68 += 12;
                            } else {
                                sp68 += 8;
                            }
                        } else {
                            t = (y << 8) / 240;
                            if (t < 0) {
                                t = 0;
                            } else if (t > 255) {
                                t = 255;
                            }
                            if (D_800AB488[pi].kind == 0) {
                                SETCOL(t, 0x60, ~t);
                            } else if (D_800AB488[pi].kind == 1) {
                                SETCOL(~t, 0x30, t);
                            } else {
                                SETCOL(t, 0x90, ~t);
                            }
                            DrawText(D_800AB488[pi].s, 0x100, y, 1, D_800AB488[pi].kind, 0, state);
                        }
                    }
                    if (D_800AB488[pi].kind == 2) {
                        y += 12;
                    } else if (D_800AB488[pi].kind == 1) {
                        y += 24;
                    } else {
                        y += 16;
                    }
                    y += 3;
                }
                CLIP_OFF();
            }
            break;
        case 99:
            if (gSplitScreen == 1) {
                if (D_800B0C10 == 0) {
                    top = D_800DFEF6;
                    sp50 = 120 - D_800DFEF8[0] / 2;
                } else {
                    top = D_800DFEF8[0] / 2 + 120;
                    sp50 = 240 - D_800DFEF8[1];
                }
            } else {
                sp50 = 240 - D_800DFEF8[1];
                top = D_800DFEF6;
            }
            DrawPrompt(0x20, top, 2);
            DrawFinalLapText(0x20, sp50, 2);
            if (D_800B07D0 % 60 < 45) {
                DrawText(txtPaused, 0x1E0, top, 8, 0, 4, 0x60);
            }
            x = 0x100;
            if (gSplitScreen == 1) {
                y = (D_800B0C10 * 2 + 1) * 60;
                D_800B0688 = D_800DFEF0[0] + D_800B0C10 * 120;
                D_800B068A = (D_800B0C10 + 1) * 120 - D_800DFEF0[1] / 2 - 1;
            } else {
                y = 120;
                CLIP_ON();
            }
            n = 0;
            sp50 = y;
            y = y - (D_800B07AB - 1) * 8;
            if (D_800B07CD != 0) {
                sprintf(BUF, D_800B06E4, txtMusicVolume, D_800B0E30);
                ITEMB(x, y, n, D_800B0C10);
                sprintf(BUF, D_800B06E4, txtSoundVolume, D_800B0E31);
                ITEMB(x, y, n, D_800B0C10);
            } else {
                switch (D_800B0E78) {
                case 0:
                    ITEM(txtContinue, x, y, n, D_800B0C10);
                    ITEM(txtRetire, x, y, n, D_800B0C10);
                    ITEM(txtRestart, x, y, n, D_800B0C10);
                    ITEM(txtAdjustSound, x, y, n, D_800B0C10);
                    break;
                case 12:
                    ITEM(txtContinue, x, y, n, D_800B0C10);
                    break;
                case 4:
                    ITEM(txtContinue, x, y, n, D_800B0C10);
                    ITEM(txtPoints, x, y, n, D_800B0C10);
                    ITEM(txtAdjustSound, x, y, n, D_800B0C10);
                    SETCOL(0xFF, 0x1F, 0x1F);
                    ITEM(txtQuitTournament, x, y, n, D_800B0C10);
                    break;
                case 6:
                    DrawBattleScores(sp50);
                    break;
                case 1:
                case 5:
                case 8:
                case 10:
                case 11:
                    SETCOL(0x1F, 0xFF, 0x1F);
                    ITEM(txtYes, x, y, n, D_800B0C10);
                    SETCOL(0xFF, 0x1F, 0x1F);
                    ITEM(txtNo, x, y, n, D_800B0C10);
                    break;
                case 9:
                    ITEM(txtContinue, x, y, n, D_800B0C10);
                    ITEM(txtRetire, x, y, n, D_800B0C10);
                    ITEM(txtAdjustSound, x, y, n, D_800B0C10);
                    break;
                case 7:
                    ITEM(txtContinue, x, y, n, D_800B0C10);
                    ITEM(txtRetire, x, y, n, D_800B0C10);
                    ITEM(txtGameStatus, x, y, n, D_800B0C10);
                    ITEM(txtAdjustSound, x, y, n, D_800B0C10);
                    break;
                }
            }
            CLIP_OFF();
            break;
        case 18:
            DrawText(txtTournamentChampion, 0x100, 0x1E, 0, 0, 4, 0x60);
            DrawText(D_800AB124[D_800C355A].name, 0x100, 0x36, 0, 1, 5, 0x60);
            PAUSEMSG(gFrameCount);
            if (D_800C1E48 < 3) {
                t = 30;
                if (D_800C1E48 == 2) {
                    t = 20;
                }
                pj = D_800C1DEF;
                if (pj == 1 && D_800C1E30[0] == 0) {
                    if (D_800E02B1[D_800C1E48 * 2] < t) {
                        sprintf(BUF, txtCanYouGetNPoints, t);
                        DrawText(BUF, 0x100, 0xB4, 0, pj, 6, 0x60);
                    } else {
                        DrawSpriteRotated(0x100, 0xB4, 0x10, 0x10, 0, 0, 0xC0, 0x80, 0x37, 0x37, 0x80, 0x80, 0x80, 0x15, 0xB, 0x60);
                    }
                }
            }
            break;
        case 1:
            if (D_800B0BD2 != 0) {
                c = 30;
                h = gFrameCount;
                if (gCourse != c) {
                    DrawText(txtDemo, 0x100, 0x1E, 0, 1, 6, 0x60);
                }
                if (h % 60 < 45 && (gFadeDone != 0 || D_800B0EBE != 0)) {
                    DrawText(txtPressStart, 0x100, (gSplitScreen != 0 && D_800B0BD2 == 0) ? 0x78 : 0xD2, 0, 0, 4, 0x60);
                }
            } else {
                DrawModeTitle();
                DrawRaceClock();
            }
            break;
        case 2:
            if (D_800B0BD2 != 0) {
                c = 30;
                h = gFrameCount;
                if (gCourse != c) {
                    DrawText(txtDemo, 0x100, 0x1E, 0, 1, 6, 0x60);
                }
                if (h % 60 < 45 && (gFadeDone != 0 || D_800B0EBE != 0)) {
                    DrawText(txtPressStart, 0x100, (gSplitScreen != 0 && D_800B0BD2 == 0) ? 0x78 : 0xD2, 0, 0, 4, 0x60);
                }
            } else {
                DrawModeTitle();
                DrawRaceClock();
            }
            break;
        case 3:
        case 7:
        case 20:
            DrawModeTitle();
        case 11:
            DrawRaceClock();
            break;
        case 0: {
            int sw;
            DrawFinalLapText(0x20, 0xF0 - D_800DFEF8[1], 2);
            DrawPrompt(0x20, D_800DFEF6, 2);
            DrawText(D_800AB364[D_800B0E38][D_800B0E32], 0x1E0, 0x1E, 8, 0, 4, 0x60);
            {
                int tm = gBestTimes[D_800B0E38][D_800B0E32].time / 3;
                int mins = tm / 6000;
                short cs = tm % 100;
                D_800B0C6A = cs / 10;
                D_800B0D8E = mins;
                D_800B0B4C = cs;
                D_800B0D60 = tm / 100 - mins * 60;
            }
            sprintf(BUF, D_800226D0, (u16)(gEvent - 2) < 2 ? txtBestTime : txtBestLap, D_800B0D8E,
                          (short)(D_800B0D60 / 10), (short)(D_800B0D60 % 10), (short)(D_800B0B4C / 10), (short)(D_800B0B4C % 10));
            x = 0x100;
            DrawText(BUF, 0x1E0, 0xD2, 8, 0, 4, 0x60);
            y = 120 - (D_800B07AB - 1) * 8;
            CLIP_ON();
            n = 0;
            sw = D_800B0EA2;
            switch (sw) {
            case 0:
                switch (gEvent) {
                case 0:
                case 1:
                    t = D_800E038C;
                    sprintf(BUF, D_800226B8, gCourse == 31 ? txt1PlayerBattleRace : txt1PlayerRace, t, t == 1 ? txtLap : txtLaps);
                    ITEMB(x, y, n, 0);
                    t = D_800E038D;
                    sprintf(BUF, D_800226B8, gCourse == 31 ? txt2PlayerBattleRace : txt2PlayerRace, t, t == 1 ? txtLap : txtLaps);
                    ITEMB(x, y, n, 0);
                    break;
                case 2:
                    ITEM(txt1PlayerBattle, x, y, n, 0);
                    ITEM(txt2PlayerBattle, x, y, n, 0);
                    break;
                case 3:
                    ITEM(txt1PlayerStuntTrial, x, y, n, 0);
                    ITEM(txt2PlayerStuntRace, x, y, n, 0);
                    break;
                }
                sprintf(BUF, D_800B06D0, D_800AB364[D_800B0E38][D_800B0E32], txtSecrets);
                ITEMB(x, y, n, 0);
                SETCOL(0x1F, 0xFF, 0x1F);
                ITEM(txtGameMenu, x, y, n, 0);
                SETCOL(0xFF, 0x1F, 0x1F);
                ITEM(txtBackToMainMenu, x, y, n, 0);
                if (gStatusChanged != 0) {
                    SETCOL(0xFF, 0x1F, 0x1F);
                    ITEM(txtGameStatusChangedSaveGame, x, y, n, 0);
                }
                break;
            case 11:
                t = D_800E038C;
                sprintf(BUF, D_800226B8, txt1PlayerRace, t, t == 1 ? txtLap : txtLaps);
                ITEMB(x, y, n, 0);
                t = D_800E038D;
                sprintf(BUF, D_800226B8, txt2PlayerRace, t, t == 1 ? txtLap : txtLaps);
                ITEMB(x, y, n, 0);
                sprintf(BUF, D_800B06D8, txtReverseRace, D_800B07F0 == 1 ? txt1Player : txt2Players);
                ITEMB(x, y, n, 0);
                sprintf(BUF, D_800B06D8, txtBattle, D_800B07F1 == 1 ? txt1Player : txt2Players);
                ITEMB(x, y, n, 0);
                sprintf(BUF, D_800B06D8, txtBattleRace, D_800B07F2 == 1 ? txt1Player : txt2Players);
                ITEMB(x, y, n, 0);
                ITEM(txtChickenChase, x, y, n, 0);
                SETCOL(0xFF, 0x1F, 0x1F);
                ITEM(txtBackToCredits, x, y, n, 0);
                if (gStatusChanged != 0) {
                    SETCOL(0xFF, 0x1F, 0x1F);
                    ITEM(txtGameStatusChangedSaveGame, x, y, n, 0);
                }
                break;
            case 12:
                ITEM(txt1PlayerBattle, x, y, n, 0);
                ITEM(txt2PlayerBattle, x, y, n, 0);
                ITEM(txtChickenChase, x, y, n, 0);
                SETCOL(0xFF, 0x1F, 0x1F);
                ITEM(txtBackToCredits, x, y, n, 0);
                if (gStatusChanged != 0) {
                    SETCOL(0xFF, 0x1F, 0x1F);
                    ITEM(txtGameStatusChangedSaveGame, x, y, n, 0);
                }
                break;
            case 8:
                if (REC.flags & 8) {
                    sprintf(BUF, D_800B06D8, gCourse == 31 ? txtReverseBattleRace : txtReverseRace, D_800B07F0 == 1 ? txt1Player : txt2Players);
                } else {
                    CPY(BUF, D_800AFF3C);
                }
                ITEMB(x, y, n, 0);
                if (REC.flags & 0x10) {
                    sprintf(BUF, D_800B06D8, txtBattle, D_800B07F1 == 1 ? txt1Player : txt2Players);
                } else {
                    CPY(BUF, D_800AFF3C);
                }
                ITEMB(x, y, n, 0);
                if (REC.flags & 4) {
                    if (gCourse == 31) {
                        strcpy_(BUF, txtChickenChase);
                    } else {
                        sprintf(BUF, D_800B06D8, txtBattleRace, D_800B07F2 == 1 ? txt1Player : txt2Players);
                    }
                } else {
                    CPY(BUF, D_800AFF3C);
                }
                ITEMB(x, y, n, 0);
                str = D_800AFF3C;
                if (REC.flags & 0x80) {
                    str = txtPlayMovie;
                }
                ITEM(str, x, y, n, 0);
                break;
            case 9:
                t = REC.flags;
                if ((gCourse == 27 && (t & 8)) || (gCourse != 27 && (t & 0x18) == 0x18)) {
                    if (gCourse == 27) {
                        sprintf(BUF, D_800B06D8, txtDogfight, D_800B07F0 == 1 ? txt1Player : txt2Players);
                    } else {
                        strcpy_(BUF, txtBossChallenge);
                    }
                } else {
                    CPY(BUF, D_800AFF3C);
                }
                ITEMB(x, y, n, 0);
                if ((gCourse == 27 && (t & 0x10)) || (gCourse != 27 && (t & 0x100))) {
                    if (gCourse == 27) {
                        sprintf(BUF, D_800B06D8, txtDoozerBattle, D_800B07F1 == 1 ? txt1Player : txt2Players);
                    } else {
                        sprintf(BUF, D_800B06D8, txtBattleAsBoss, D_800AB0DC[D_800B0E38][D_800B07F3]);
                    }
                } else {
                    CPY(BUF, D_800AFF3C);
                }
                ITEMB(x, y, n, 0);
                if (REC.flags & 4) {
                    strcpy_(BUF, txtChickenChase);
                } else {
                    CPY(BUF, D_800AFF3C);
                }
                ITEMB(x, y, n, 0);
                str = D_800AFF3C;
                if (REC.flags & 0x80) {
                    str = txtPlayMovie;
                }
                ITEM(str, x, y, n, 0);
                break;
            case 10:
                if (REC.flags & 8) {
                    sprintf(BUF, D_800B06D8, txtReverse, D_800B07F0 == 1 ? txt1Player : txt2Players);
                } else {
                    CPY(BUF, D_800AFF3C);
                }
                ITEMB(x, y, n, 0);
                if (REC.flags & 0x10) {
                    strcpy_(BUF, txtBattle);
                } else {
                    CPY(BUF, D_800AFF3C);
                }
                ITEMB(x, y, n, 0);
                if (REC.flags & 4) {
                    strcpy_(BUF, txtChickenChase);
                } else {
                    CPY(BUF, D_800AFF3C);
                }
                ITEMB(x, y, n, 0);
                str = D_800AFF3C;
                if (REC.flags & 0x80) {
                    str = txtPlayMovie;
                }
                ITEM(str, x, y, n, 0);
                break;
            case 6:
                ITEM(txtAdventure, x, y, n, 0);
                ITEM(txtGameStatus, x, y, n, 0);
                ITEM(txtChangeCourse, x, y, n, 0);
                sprintf(BUF, D_800B06D8, txtTournament, D_800B07ED == 1 ? txt1Player : txt2Players);
                ITEMB(x, y, n, 0);
                break;
            case 1:
                for (pi = 0; pi < 7; pi++) {
                    if (pi == 6) {
                        SETCOL(0, 0x7F, 0xFF);
                    }
                    ITEM(D_800AB0C0[pi], x, y, n, 0);
                }
                break;
            case 2:
                for (pi = 0; pi < 4; pi++) {
                    t = gBestTimes[D_800B0F12][pi].flags & 1;
                    strcpy_(BUF, t ? D_800AB364[D_800B0F12][pi] : D_800AFF3C);
                    if (t && (s8)gMenuCursor[0] == pi) {
                        strcat(BUF, D_800B070C);
                        {
                            char *sfx;
                            SUFFIX(sfx, D_800B0F12, pi);
                            strcat(BUF, sfx);
                        }
                    }
                    if (gCourse == gCourseGrid[D_800B0F12][pi]) {
                        D_800B06AE = 0;
                    }
                    ITEMB(x, y, n, 0);
                }
                break;
            case 7:
                DrawOptionsText(sw);
                break;
            case 4:
                {
                    int v = D_800C1DEE;
                    if (v == 6) {
                        strcpy_(BUF, txtStartTieBreaker);
                    } else {
                        if (D_800C1E4C == 0) {
                            sprintf(BUF, D_800B06EC, txtStartRace, v + 1);
                        } else {
                            sprintf(BUF, D_800B06EC, txtStartBattle, v + 1);
                        }
                    }
                }
                ITEMB(x, y, n, 0);
                ITEM(txtPoints, x, y, n, 0);
                SETCOL(0xFF, 0x1F, 0x1F);
                ITEM(txtQuitTournament, x, y, n, 0);
                break;
            case 3:
                DrawBattleScores(0x78);
                break;
            case 5:
                SETCOL(0x1F, 0xFF, 0x1F);
                ITEM(txtYes, x, y, n, 0);
                SETCOL(0xFF, 0x1F, 0x1F);
                ITEM(txtNo, x, y, n, 0);
                break;
            }
            CLIP_OFF();
            break;
        }
        case 10:
            if (D_800B0A64 == 0) {
                PAUSEMSG(D_800B0AF0);
            }
            break;
        case 17:
            switch (D_800B0A64) {
            case 1:
                strcpy_(BUF, gEvent != 2 ? txtRacePoints : txtBattlePoints);
                pj = 4;
                state = 0x60;
                DrawText(BUF, 0x1E0, D_800DFEF0[0], 8, 0, pj, state);
                DrawText(D_800AB364[D_800B0E38][D_800B0E32], 0x1E0, 0xF0 - D_800DFEF4, 8, 0, pj, state);
                sp48 = 0x3E;
                x = 0x100 - (gNumRacers - 1) * (sp48 / 2);
                y = 0x78;
                if (D_800B0D98 >= 60) {
                    t = (D_800B0D98 - 60) % 240;
                    t = t / 60;
                } else {
                    t = 0;
                }
                DrawText(D_800AB468[D_800C1E4C == 1 ? t + 4 : t], 0x100, y + t * 15, 0, 2, 4, 0x60);
                for (pi = 0; pi < gNumRacers; pi++) {
                    n = gRankOrder[pi][0];
                    pj = 4;
                    if (n < D_800C1DEF && (D_800B0D98 & 0x1F) >= 16) {
                        pj = 5;
                    }
                    DrawText(D_800AB3F8[pi].name, x, y - 0x40, 0, 0, pj, 0x60);
                    if (D_800C1DEF == 2 || (D_800C1DEF == 1 && (u32)(pi - 2) < 2)) {
                        h = 0;
                    } else {
                        h = 1;
                    }
                    if (t != 0 || h) {
                        BUF[0] = D_800C1E08[n * 5] + '0';
                        BUF[1] = 0;
                        state = 0x60;
                        if (BUF[0] == '0') {
                            state = 0;
                            pj = 7;
                        } else {
                            pj = 5;
                        }
                        DrawText(BUF, x, y, 0, 2, pj, state);
                    }
                    if (t != 1 || h) {
                        BUF[0] = D_800C1E09[n * 5] + '0';
                        BUF[1] = 0;
                        state = 0x60;
                        if (BUF[0] == '0') {
                            state = 0;
                            pj = 7;
                        } else {
                            pj = 5;
                        }
                        DrawText(BUF, x, y + 15, 0, 2, pj, state);
                    }
                    if (t != 2 || h) {
                        BUF[0] = D_800C1E0A[n * 5] + '0';
                        BUF[1] = 0;
                        state = 0x60;
                        if (BUF[0] == '0') {
                            state = 0;
                            pj = 7;
                        } else {
                            pj = 5;
                        }
                        DrawText(BUF, x, y + 30, 0, 2, pj, state);
                    }
                    if (t != 3 || h) {
                        BUF[0] = D_800C1E0B[n * 5] + '0';
                        BUF[1] = 0;
                        state = 0x60;
                        if (BUF[0] == '0') {
                            state = 0;
                            pj = 7;
                        } else {
                            pj = 5;
                        }
                        DrawText(BUF, x, y + 45, 0, 2, pj, state);
                    }
                    BUF[0] = D_800C1E0C[n * 5] + '0';
                    BUF[1] = 0;
                    DrawText(BUF, x, y + 0x40, 0, 0, 6, 0x60);
                    x += sp48;
                }
                DrawFinalLapText(0x20, 0xD2, 2);
                break;
            case 2:
                DrawText(txtTournamentPoints, 0x1E0, 0x1E, 8, 0, 4, 0x60);
                if (gFadeDone != 0) {
                    pi = D_800C1DEE + 1;
                } else {
                    pi = D_800C1DEE;
                }
                if (pi < 6) {
                    strcpy_(BUF, txtAfter);
                    sprintf(BUF, D_800226E0, txtAfter, pi,
                                  D_800C1E4C == 0 ? (pi == 1 ? txtRace : txtRaces) : (pi == 1 ? txtBattle : txtBattles));
                } else {
                    strcpy_(BUF, txtFinalTable);
                }
                DrawText(BUF, 0x1E0, 0xF0 - D_800DFEF4, 8, 0, 4, 0x60);
                sp48 = 0x44;
                x = 0x100 - (gNumRacers - 1) * (sp48 / 2);
                y = 0x78;
                for (pi = 0; pi < gNumRacers; pi++) {
                    n = D_800C1E30[pi];
                    col = 4;
                    if (gRacers[n].pos < D_800C1DEF && (D_800B0D98 & 0x1F) >= 16) {
                        col = 5;
                    }
                    DrawText(D_800AB3F8[pi].name, x, y - 44, 0, 0, col, 0x60);
                    n = D_800C1E00[n];
                    sprintf(BUF, D_800B0710, (short)(n / 10), (short)(n % 10));
                    DrawText(BUF, x, y + 44, 0, 0, 7, 0x60);
                    x += sp48;
                }
                DrawFinalLapText(0x20, 0xD2, 2);
                DrawPrompt(0x20, 0x1E, 2);
                break;
            }
            break;
        case 15:
            switch (gMode) {
            case 16: {
                int sb;
                x = 0x100;
                n = 0;
                y = 120 - (D_800B07AB - 1) * 8;
                sb = D_800B07CD;
                if (sb != 0) {
                    sprintf(BUF, D_800B06E4, txtMusicVolume, D_800B0E30);
                    ITEMB(x, y, n, 0);
                    sprintf(BUF, D_800B06E4, txtSoundVolume, D_800B0E31);
                    ITEMB(x, y, n, 0);
                    DrawFinalLapText(0x100, 0xD2, 0);
                    DrawPrompt(0x100, 0x1E, 0);
                } else {
                    switch (D_800B0E8A) {
                    case 0:
                        if (gFrameCount >= 600) {
                            PAUSEMSG(gFrameCount);
                        }
                        if (D_800B080F != 0 && D_800B0811 != -1) {
                            switch (D_800B0811) {
                            case 1:
                                strcpy_(BUF, txtMuppetsAndVehicles);
                                break;
                            case 2:
                                strcpy_(BUF, txtStudio);
                                break;
                            case 3:
                                strcpy_(BUF, txtArches);
                                break;
                            case 4:
                                strcpy_(BUF, txtFraggleRock);
                                break;
                            case 5:
                                strcpy_(BUF, txtEndCourses);
                                break;
                            case 6:
                                strcpy_(BUF, txtReset);
                                break;
                            case 7:
                                *(Str12 *)BUF = *(Str12 *)D_800226EC;
                                break;
                            }
                            DrawText(BUF, 0x100, 0x1E, 0, 1, D_800B0811 == 6 ? 7 : 5, 0x60);
                        }
                        break;
                    case 6:
                        ITEM(txtNewGame, x, y, n, 0);
                        ITEM(txtMemoryCard, x, y, n, 0);
                        DrawFinalLapText(0x100, 0xD2, 0);
                        break;
                    case 1:
                        ITEM(txtMeetTheMuppets, x, y, n, 0);
                        ITEM(txtGameStatus, x, y, n, 0);
                        ITEM(txtSelectCourse, x, y, n, 0);
                        sprintf(BUF, D_800B06D8, txtTournament, D_800B07ED == 1 ? txt1Player : txt2Players);
                        ITEMB(x, y, n, 0);
                        ITEM(txtOptions, x, y, n, 0);
                        if (gStatusChanged != 0) {
                            SETCOL(0xFF, 0x1F, 0x1F);
                            ITEM(txtGameStatusChangedSaveGame, x, y, n, 0);
                        }
                        DrawPrompt(0x100, 0x1E, 0);
                        DrawFinalLapText(0x100, 0xD2, 0);
                        break;
                    case 2:
                        DrawOptionsText(sb);
                        DrawPrompt(0x100, 0x1E, 0);
                        DrawFinalLapText(0x100, 0xD2, 0);
                        break;
                    case 3:
                        ITEM(txtAdjustSound, x, y, n, 0);
                        ITEM(txtSetControllers, x, y, n, 0);
                        ITEM(txtAdjustScreen, x, y, n, 0);
                        ITEM(txtMemoryCard, x, y, n, 0);
                        str = D_800AFF3C;
                        if (*(s8 *)&D_800E02B9 != 0) {
                            str = txtTheEnd;
                        }
                        ITEM(str, x, y, n, 0);
                        DrawPrompt(0x100, 0x1E, 0);
                        DrawFinalLapText(0x100, 0xD2, 0);
                        break;
                    case 4:
                        DrawRect(0x3E, 0x1D, 0x40, 2, 0xFF, 0, 0xFF);
                        DrawRect(0x3E, 0x1D, 4, 0x1E, 0xFF, 0, 0xFF);
                        DrawRect(0x182, 0x1D, 0x40, 2, 0xFF, 0, 0xFF);
                        DrawRect(0x1BE, 0x1D, 4, 0x1E, 0xFF, 0, 0xFF);
                        DrawRect(0x182, 0xD1, 0x40, 2, 0xFF, 0, 0xFF);
                        DrawRect(0x1BE, 0xB5, 4, 0x1E, 0xFF, 0, 0xFF);
                        DrawRect(0x3E, 0xD1, 0x40, 2, 0xFF, 0, 0xFF);
                        DrawRect(0x3E, 0xB5, 4, 0x1E, 0xFF, 0, 0xFF);
                        DrawRect(0, 0, 0x200, 0x1E, 0x40, 0, 0x40);
                        DrawRect(0, 0xD2, 0x200, 0x1E, 0x40, 0, 0x40);
                        DrawRect(0, 0, 0x40, 0xF0, 0x40, 0, 0x40);
                        DrawRect(0x1C0, 0, 0x40, 0xF0, 0x40, 0, 0x40);
                        DrawFinalLapText(0x100, 0xD2, 0);
                        DrawPrompt(0x100, 0x1E, 0);
                        pi = RSIN((D_800B07D4 & 0xF) << 8) / 4096 + 9;
                        if (D_800B0D44 > 0) {
                            DrawTriangle(0x80, 0x78, 0xC00, 0xFF, 0, 0, pi, pi);
                        }
                        if (D_800B0D44 < 32) {
                            DrawTriangle(0x180, 0x78, 0x400, 0xFF, 0, 0, pi, pi);
                        }
                        if (D_800B0D48 > 0) {
                            DrawTriangle(0x100, 0x3C, 0, 0xFF, 0, 0, pi, pi);
                        }
                        if (D_800B0D48 < 32) {
                            DrawTriangle(0x100, 0xB4, 0x800, 0xFF, 0, 0, pi, pi);
                        }
                        break;
                    }
                }
                break;
            }
            case 12:
                pi = (s8)gMenuCursor[0];
                n = (s8)D_800B0E25[0];
                DrawText(D_800AB0C0[pi], 0x100, 0x3C, 0, 0, 4, 0x60);
                if (!(gBestTimes[pi][n].flags & 1)) {
                    CPY(BUF, D_800AFF3C);
                    col = 7;
                } else {
                    {
                        char *sfx;
                        SUFFIX(sfx, pi, n);
                        DrawText(sfx, 0x100, 0x9F, 0, 2, 1, 0x60);
                    }
                    col = 5;
                    strcpy_(BUF, D_800AB364[pi][n]);
                }
                DrawText(BUF, 0x100, 0xB4, 0, 1, col, 0x60);
                x = D_800B0B22;
                if (gFadeDone != 0 || D_800B0EBE != 0) {
                    sprintf(BUF, D_800B0718, txtMusic);
                    SETCOL(0xDC, 0x50, 0x28);
                    DrawText(BUF, 0x180, 0xD2, 0, 0, 0, (gBestTimes[pi][n].flags & 1) ? 0x60 : 0);
                    sprintf(BUF, D_800B06F4, D_800B01C4);
                    SETCOL(0xDC, 0x60, 0xBC);
                    DrawText(BUF, 0x80, 0xD2, 0, 0, 0, (gBestTimes[pi][n].flags & 0x80) ? 0x60 : 0);
                    sprintf(BUF, D_800B0720, D_800B0158);
                    SETCOL(0x68, 0x84, 0xDC);
                    DrawText(BUF, 0x100, 0xD2, 0, 0, 0, (gBestTimes[pi][n].flags & 1) ? 0x60 : 0);
                }
                pi = (RSIN((D_800B07D4 & 0xF) << 8) / 4096 + 9) / 2;
                if ((s8)D_800B0E25[0] > 0) {
                    DrawTriangle(0xF0 - x / 2, 0xB4, 0xC00, 0xFF, 0, 0, pi, pi);
                }
                if ((s8)D_800B0E25[0] < 3) {
                    DrawTriangle(x / 2 + 0x110, 0xB4, 0x400, 0xFF, 0, 0, pi, pi);
                }
                if ((s8)gMenuCursor[0] > 0) {
                    DrawTriangle(0x100, 0x2D, 0, 0xFF, 0, 0, pi, pi);
                }
                if ((s8)gMenuCursor[0] < 6) {
                    DrawTriangle(0x100, 0x4A, 0x800, 0xFF, 0, 0, pi, pi);
                }
                break;
            case 13:
                {
                    int m;
                    t = gCharacterGrid[(s8)gMenuCursor[0]][(s8)D_800B0E25[0]];
                    if (t != -1 && (m = D_800E02BC & (1 << t))) {
                        strcpy_(BUF, D_800AB124[t].name);
                        col = 5;
                        state = 0x60;
                    } else {
                        CPY(BUF, D_800AFF3C);
                        col = 7;
                        state = 0;
                    }
                    DrawText(BUF, 0x100, 0xB4, 0, 1, col, 0x60);
                    if (gFadeDone != 0 || D_800B0EBE != 0) {
                        sprintf(BUF, D_800B0720, txtTestDrive);
                        SETCOL(0x68, 0x84, 0xDC);
                        DrawText(BUF, 0x100, 0xD2, 0, 0, 0, state);
                    }
                }
                break;
            case 14:
                DrawRating(0x80, 0xB8, D_800ACDB1[D_800C3559[0] * 8], D_800B0DEC, D_800B0DEE);
                DrawSprite(0x70, 0xA8, 0xE0, 0xE0, 0x20, 0x20, 0x80, 0x80, 0x80, 0x15, 1, 0x60);
                DrawRating(0x100, 0xB8, D_800ACDB3[D_800C3559[0] * 8], D_800B0CE2, D_800B0CE4);
                DrawSprite(0xF0, 0xA8, 0, 0xE0, 0x20, 0x20, 0x80, 0x80, 0x80, 0x15, 1, 0x60);
                DrawRating(0x180, 0xB8, D_800ACDB2[D_800C3559[0] * 8], D_800B0F2C, D_800B0F30);
                DrawSprite(0x16C, 0xA8, 0xC0, 0, 0x28, 0x20, 0x80, 0x80, 0x80, 0x15, 1, 0x60);
                DrawText(D_800AB2A4[D_800C3559[0]], 0x100, 0x3C, 0, 1, 5, 0x60);
                break;
            }
            break;
        }
    }
    if (gSplitScreen == 1) {
        DrawRect(0, 0x77, 0x200, 2, 0, 0, 0);
    }
    if (D_800DFEF0[0] != 0) {
        DrawRect(0, 0, 0x200, D_800DFEF0[0], 0, 0, 0);
    }
    if (D_800DFEF0[1] != 0) {
        DrawRect(0, 0x78 - D_800DFEF0[1] / 2, 0x200, D_800DFEF0[1], 0, 0, 0);
    }
    if (D_800DFEF4 != 0) {
        DrawRect(0, 0xF0 - D_800DFEF4, 0x200, D_800DFEF4, 0, 0, 0);
    }
    if (D_800B0BD0 != 0 && gSplitScreen == 1) {
        DrawRectBlend(0, D_800B0C10 * 0x78, 0x200, 0x78, 0, 0, 0, 0);
    }
    if (sp68 != 999) {
        DrawSpriteRotated(0x100, sp68, 0x1C, 0x1C, 0, 0, 0xC0, 0x80, 0x37, 0x37, 0x80, 0x80, 0x80, 0x15, 0xB, D_800B0F60 == 0 ? 0x60 : 0);
    }
    AddDrawMode();
    HeapStats(&sp40, &sp44);
}

char D_800AFF3C[2] = "?";
