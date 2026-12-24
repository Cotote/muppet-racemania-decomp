/* verify-rodata: 0x80022A0C */
#include "common.h"
char *txtBeat;
char *txtBeatSweetums, *txtBeatBeauregaard, *txtBeatBillGillAndJill, *txtBeatMarleyAndMarley, *txtBeatTheChief, *txtBeatVanNeuter;
char *txtReady, *txtBattleTheMuppets, *txt2PlayerBattle, *txtDoozerBattle;
char *txtRace1Lap, *txtRaceNLaps, *txtCatchNChickens, *txtCopyTheButtons, *txtFinishTheCourse;
s8 gSplitScreen;
typedef struct { char *s; int pad; } NameEnt;
typedef struct { u8 pad[10]; u8 u, v, clut; u8 pad2[7]; } Icon;
extern short gSinTable[];
extern NameEnt D_800AB128[];
extern Icon gCharacterIcons[];
extern char D_800B06D0[];
extern int D_800B07D4;
extern short gModeFlags;
extern short D_800B07F8;
extern short gEvent;
extern int gCountdown;
extern short gMode;
extern short gNumLaps;
extern short gNumRacers;
extern s8 D_800B0E38;
extern s8 D_800B0EBD;
extern int gCourse;
typedef struct { u8 pad[0x4B2]; u8 icon; u8 pad2[0x504 - 0x4B3]; } Player;
extern Player gRacers[];
extern u8 D_800C3A5E;
extern char gTextBuf[];
extern void sprintf(char *, char *, ...);
extern void strcpy_(char *, char *);
extern void DrawText(char *, int, int, int, int, int, int);
extern void DrawSpriteRotated(short, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);

void DrawModeTitle(void) {
    short m, i;
    int a, x;

    if (gCountdown == 0) return;
    if (gCountdown >= D_800B07F8) {
        if ((gEvent != 3 && D_800B0E38 < 7) || gCountdown >= D_800B07F8 + 15) {
            m = gMode;
            if (m == 1 && (gModeFlags & 0x10)) {
                sprintf(gTextBuf, D_800B06D0, txtBeat, D_800AB128[D_800C3A5E].s);
                DrawText(gTextBuf, 0x100, 0x1E, 0, m, 7, 0x60);
            }
            switch (gMode) {
            case 1:
                if (gNumLaps == 1) strcpy_(gTextBuf, txtRace1Lap);
                else sprintf(gTextBuf, txtRaceNLaps, gNumLaps);
                break;
            case 2:
                if (gModeFlags & 0x100) strcpy_(gTextBuf, txtDoozerBattle);
                else if (gSplitScreen == 0) strcpy_(gTextBuf, txtBattleTheMuppets);
                else strcpy_(gTextBuf, txt2PlayerBattle);
                break;
            case 3:
                strcpy_(gTextBuf, txtFinishTheCourse);
                break;
            case 7:
                switch (gCourse) {
                case 5: strcpy_(gTextBuf, txtBeatSweetums); break;
                case 19: strcpy_(gTextBuf, txtBeatBeauregaard); break;
                case 20: strcpy_(gTextBuf, txtBeatBillGillAndJill); break;
                case 13: strcpy_(gTextBuf, txtBeatMarleyAndMarley); break;
                case 21: strcpy_(gTextBuf, txtBeatTheChief); break;
                case 14: strcpy_(gTextBuf, txtBeatVanNeuter); break;
                }
                break;
            case 20:
                sprintf(gTextBuf, txtCatchNChickens, D_800B0EBD);
                break;
            }
            DrawText(gTextBuf, 0x100, gSplitScreen ? 0x78 : 0xD2, 0, 1, 5, 0x60);
            if (gSplitScreen == 0 && (u16)(gMode - 1) < 2 && !(gModeFlags & 0x10)) {
                x = 0x100 - ((gNumRacers - 2) << 5);
                a = (D_800B07D4 & 0x1F) << 7;
                for (i = 1; i < gNumRacers; i++) {
                    DrawSpriteRotated(x, 0x3C, 0x10, 0x10, 4, (gSinTable[a] / 128) & 0xFFF,
                                  gCharacterIcons[gRacers[i].icon].u, gCharacterIcons[gRacers[i].icon].v,
                                  0x2F, 0x2F, 0x80, 0x80, 0x80, gCharacterIcons[gRacers[i].icon].clut, 0, 0x60);
                    x += 0x40;
                    a = (a - 0x333) & 0xFFF;
                }
            }
        }
    } else {
        if (gMode == 1 && gCountdown >= 0x87)
            DrawText(txtCopyTheButtons, 0x100, gSplitScreen ? 0x78 : 0xD2, 0, gMode, 7, 0x60);
        if (gCountdown < 0x78 && gCountdown % 30 >= 15)
            DrawText(txtReady, 0x100, gSplitScreen ? 0x78 : 0xD2, 0, 1, 6, 0x60);
    }
}
