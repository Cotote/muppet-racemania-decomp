#include "common.h"
/* DrawRaceClock - draws the race clock (or the time left in a time trial / challenge) as M'SS"C at a
 * position that depends on the game mode and split screen; also holds two hidden helpers:
 * DrawPressStart (flashing banner text) and GetEventName (picks a message string by kind and slot). */
s8 gSplitScreen;
short D_800B0D8E;
short D_800B0D60;
short D_800B0B4C;
short D_800B0C6A;
char *txtDemo;
char *txtPressStart;
char *txtRace;
char *txtBattle;
char *txtBattleRace;
char *txtStunt;
char *txtRaceA;
char *txtRaceB;
extern int gCountdown;
extern short D_800B07E6;
extern short gMode;
extern short gEvent;
extern int D_800ACF30[];
extern int gRaceTime;
extern char gTextBuf[];
extern char D_800226C4[];
extern u8 D_800B0BD2;
extern int gCourse;
extern u8 gFadeDone;
extern u8 D_800B0EBE;
extern void sprintf(char *, char *, ...);
extern int DrawText(char *, int, int, int, int, int, int);

void DrawRaceClock(void) {
    short x, y;
    int t, u, m;

    if (gCountdown != 0)
        return;
    if (D_800B07E6 == 0 && gMode != 7) {
        if (gMode == 1 && gSplitScreen == 0)
            y = 0xD2;
        else if (gSplitScreen == 1)
            y = 0x78;
        else
            y = 0x1E;
    } else {
        y = 0x1E;
    }
    x = 0x100;
    if (gEvent == 3) {
        if (gSplitScreen == 0)
            y = 0xD2;
        x = 0x1C0;
        if (D_800B07E6 == 0 && gSplitScreen == 0)
            x = 0x100;
    }
    if (gMode == 0xB)
        t = D_800ACF30[gEvent] - gRaceTime;
    else if (gMode == 7)
        t = 90000 - gRaceTime;
    else
        t = gRaceTime;
    if (t < 0)
        t = 0;
    u = t / 3;
    m = u / 6000;
    D_800B0D8E = m;
    D_800B0D60 = u / 100 - m * 60;
    D_800B0B4C = u % 100;
    D_800B0C6A = D_800B0B4C / 10;
    sprintf(gTextBuf, D_800226C4, D_800B0D8E, D_800B0D60 / 10, D_800B0D60 % 10, D_800B0C6A);
    DrawText(gTextBuf, x, y, 0, 0, 4, 0x60);
}

void DrawPressStart(int t) {
    if (D_800B0BD2 != 0 && gCourse != 0x1E)
        DrawText(txtDemo, 0x100, 0x1E, 0, 1, 6, 0x60);
    if (t % 60 < 45 && (gFadeDone != 0 || D_800B0EBE != 0)) {
        DrawText(txtPressStart, 0x100, (gSplitScreen != 0 && D_800B0BD2 == 0) ? 0x78 : 0xD2, 0, 0, 4, 0x60);
    }
}

char *GetEventName(short kind, short slot) {
    if (kind < 6) {
        if (slot == 0)
            return txtRaceA;
        if (slot == 1)
            return txtRaceB;
        if (slot == 2)
            return txtBattle;
        return txtStunt;
    }
    if (slot == 0 || slot == 2)
        return txtRace;
    if (slot == 1)
        return txtBattle;
    return txtBattleRace;
}
