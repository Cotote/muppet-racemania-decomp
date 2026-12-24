#include "common.h"
/* DrawRaceHud - single-player race HUD (sibling of DrawTimeHud): in attract/replay mode just a
 * centred banner; otherwise a rotating stat (cycle of 180 frames: speed, lap, item count), the race
 * position with its suffix, the race time (blinking in colour 7 while it equals the track record),
 * and every 0x10-flagged frame a lap/record caption.
 * DrawChickenCount - (hidden helper) time-trial HUD line: "time up" banner or the ghost caption. */
typedef struct {
    u8 pad[0x358];
    int time;                 /* 0x358 */
    u8 pad35C[0x38C - 0x35C];
    int f38C;                 /* 0x38C */
    u8 pad390[0x43C - 0x390];
    short f43C, f43E;         /* 0x43C */
    u8 pad440[0x478 - 0x440];
    short f478;               /* 0x478 */
    u8 pad47A[0x4AC - 0x47A];
    u8 f4AC;                  /* 0x4AC */
    u8 pad4AD[0x4BE - 0x4AD];
    u8 place;                 /* 0x4BE */
    u8 pad4BF[0x4CA - 0x4BF];
    u8 pos;                   /* 0x4CA */
    u8 pad4CB[0x4FB - 0x4CB];
    s8 f4FB;                  /* 0x4FB */
} Player;
typedef struct { u8 pad[8]; u16 x, y; } Win;
typedef struct { s8 o[6]; } Offs;
typedef struct { int time; u8 who, car; u16 flags; } Rec;
typedef struct { char *name; int pad; } Name;
char *txtDamage;
char *txtYouBeat;
char *txtBeatYou;
char *txtWinner;
char *txtLoser;
char *txtOutOfTime;
char *txtTime;
char *txtKnockouts;
char *txtBestCrash;
short D_800B0B22;
short D_800B0B4C, D_800B0C6A, D_800B0D60, D_800B0D8E;
s8 gSplitScreen;
extern char D_80022698[];
extern char D_800B06C8[];
extern char D_800B06D0[];
extern char D_800B06E0[];
extern char D_800B06E4[];
extern Name D_800AB128[];
extern Name D_800AB3F4[];
extern Offs D_800B06A4;
extern short gModeFlags;
extern short D_800B07E8;
extern s8 D_800B07FE;
extern int D_800B0AF0;
extern int gRaceTime;
extern s8 D_800B0EBD;
extern s8 D_800B0E32;
extern s8 D_800B0E38;
extern char gTextBuf[8];
extern char D_800DFD99;
extern Rec gBestTimes[][4];
extern void sprintf(char *, char *, ...);
extern void strcpy_(char *, char *);
extern void DrawText(char *, int, int, int, int, int, int);

static inline void SplitTime(int t) {
    int m;
    t /= 3;
    m = t / 6000;
    D_800B0D8E = m;
    D_800B0D60 = t / 100 - m * 60;
    D_800B0B4C = t % 100;
    D_800B0C6A = D_800B0B4C / 10;
}

static inline void Place(Player *p, short x, short y, short layer) {
    short place;
    Offs ofs;

    place = p->pos;
    ofs = D_800B06A4;
    D_800DFD99 = 0;
    gTextBuf[0] = place + '0';
    DrawText(gTextBuf, x, y, 0, 1, 7, layer);
    strcpy_(gTextBuf, D_800AB3F4[place - 1].name);
    DrawText(gTextBuf, x + ofs.o[place - 1], y - 5, 0, 2, 4, layer);
}

void DrawRaceHud(Player *p, Win *w) {
    short x, y, k;
    short layer;
    int time, font;
    char *s, *t;

    if (D_800B07E8 != 0) {
        if (p->place == 1 && p->time < 90000) {
            strcpy_(gTextBuf, txtWinner);
            font = 5;
        } else {
            k = p->time >= 90000;
            if (k)
                t = txtOutOfTime;
            else
                t = txtLoser;
            strcpy_(gTextBuf, t);
            font = 7;
        }
        DrawText(gTextBuf, 0x100, 0x1E, 0, 1, font, 0x60);
        return;
    }
    k = p->f38C % 180;
    x = w->x;
    y = w->y;
    layer = 0x60;
    if (k < 60) {
        sprintf(gTextBuf, D_800B06C8, p->f43C, p->f43E);
        s = txtDamage;
    } else if (k < 120) {
        sprintf(gTextBuf, D_800B06E0, p->f478);
        s = txtBestCrash;
    } else {
        sprintf(gTextBuf, D_800B06E0, p->f4FB);
        s = txtKnockouts;
    }
    DrawText(gTextBuf, x, y, 0, 0, 4, layer);
    DrawText(s, x - D_800B0B22 / 2 - 8, y, 8, 2, 5, layer);
    time = 180000;
    Place(p, x, y - 0x18, layer);
    if (p->time >= time) {
        DrawText(txtOutOfTime, x, y + 0x12, 0, 0, 4, layer);
    } else if (gSplitScreen == 0 || p->place == 1) {
        time = p->time;
        SplitTime(time);
        sprintf(gTextBuf, D_80022698, D_800B0D8E, D_800B0D60 / 10, D_800B0D60 % 10, D_800B0C6A, D_800B0B4C % 10);
        font = 4;
        if (gModeFlags == 0 && p->place == 1 && time == gBestTimes[D_800B0E38][D_800B0E32].time && (p->f38C & 0x1F) < 0x10)
            font = 7;
        DrawText(gTextBuf, x, y + 0x11, 0, 0, font, layer);
        DrawText(txtTime, x - D_800B0B22 / 2 - 8, y + 0x11, 8, 2, 5, layer);
    }
    if ((gModeFlags & 0x10) && D_800B0AF0 % 60 < 45) {
        if (p->place == 1)
            sprintf(gTextBuf, D_800B06D0, txtYouBeat, D_800AB128[D_800B07FE].name);
        else
            sprintf(gTextBuf, D_800B06D0, D_800AB128[D_800B07FE].name, txtBeatYou);
        DrawText(gTextBuf, 0x100, 0x1E, 0, 0, 6, 0x60);
    }
}

void DrawChickenCount(Player *p, Win *w) {
    short x, y;
    short same;

    x = w->x;
    y = w->y;
    if (gRaceTime >= 180000) {
        DrawText(txtOutOfTime, x, y, 0, 1, 7, 0x60);
    } else {
        same = p->f4AC == D_800B0EBD;
        sprintf(gTextBuf, D_800B06E4, same ? txtWinner : txtLoser, p->f4AC);
        DrawText(gTextBuf, 0x100, y, 0, 1, same ? 5 : 7, 0x60);
    }
}
