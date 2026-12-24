/* verify-rodata: 0x80022924 */
#include "common.h"
/* DrawTimeHud - race-time HUD (sibling of DrawRaceHud): "time up" banner, or the race time
 * (colour 7 while it equals the track record) and, from 2nd place on, the gap to the leader, the
 * "final lap" caption in single-screen mode, and in split screen the position digit (Place).
 * DrawPrizeText - (hidden helper) centred result banner for D_800B0803. */
typedef struct {
    u8 pad[0x358];
    int time;                 /* 0x358 */
    u8 pad35C[0x38C - 0x35C];
    int f38C;                 /* 0x38C */
    u8 pad390[0x4BE - 0x390];
    u8 place;                 /* 0x4BE */
    u8 pad4BF[0x4CA - 0x4BF];
    u8 pos;                   /* 0x4CA */
} Player;
typedef struct { u8 pad[8]; u16 x, y; } Win;
typedef struct { s8 c[6]; } Ofs6;
typedef struct { int time; u8 who, car; u16 flags; } Rec;
char *txtOutOfTime, *txtTime, *txtTokensCollected, *txtStarsCollected, *txtFoodCollected, *txtDoozerRescued, *txtCourseFinished, *txtMovieCollected;
short D_800B0B22;
short D_800B0B4C, D_800B0C6A, D_800B0D60, D_800B0D8E;
s8 gSplitScreen;
extern char D_80022698[];
extern char D_800226A8[];
extern char *D_800AB3F0[][2];
extern Ofs6 D_800B06A4;
typedef Ofs6 Offs;
extern short gModeFlags;
extern s8 D_800B0803;
extern int D_800B0C20;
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
    strcpy_(gTextBuf, D_800AB3F0[place - 1][1]);
    DrawText(gTextBuf, x + ofs.c[place - 1], y - 5, 0, 2, 4, layer);
}

void DrawTimeHud(Player *p, Win *w) {
    short x, y;
    int time, font, half;
    char *buf;
    short layer;

    x = w->x;
    layer = 0x60;
    y = w->y;
    if (p->time == 180000) {
        DrawText(txtOutOfTime, x, gSplitScreen ? y : 0x1E, 0, gSplitScreen == 0, 7, layer);
    } else {
        time = p->time;
        SplitTime(time);
        sprintf(gTextBuf, D_80022698, D_800B0D8E, D_800B0D60 / 10, D_800B0D60 % 10, D_800B0C6A, D_800B0B4C % 10);
        font = 4;
        if (gModeFlags == 0 && time == gBestTimes[D_800B0E38][D_800B0E32].time && (p->f38C & 0x1F) < 0x10)
            font = 7;
        buf = gTextBuf;
        DrawText(buf, x, y, 0, 0, font, layer);
        half = D_800B0B22 / 2;
        DrawText(txtTime, x - half - 8, y, 8, 2, 5, layer);
        if (p->place >= 2) {
            SplitTime(time - D_800B0C20);
            sprintf(buf, D_800226A8, D_800B0D8E, D_800B0D60 / 10, D_800B0D60 % 10, D_800B0C6A, D_800B0B4C % 10);
            DrawText(buf, x + half + 8, y, 2, 2, 7, layer);
        }
        if (gSplitScreen == 0)
            DrawText(txtCourseFinished, x, 0x1E, 0, 1, 5, layer);
    }
    if (gSplitScreen != 0)
        Place(p, x, y - 0x18, layer);
}

void DrawPrizeText(void) {
    int font = 5;
    switch (D_800B0803) {
    case 0:
        strcpy_(gTextBuf, txtOutOfTime);
        font = 7;
        break;
    case 1: strcpy_(gTextBuf, txtTokensCollected); break;
    case 2: strcpy_(gTextBuf, txtStarsCollected); break;
    case 4: strcpy_(gTextBuf, txtFoodCollected); break;
    case 8: strcpy_(gTextBuf, txtDoozerRescued); break;
    case 16: strcpy_(gTextBuf, txtMovieCollected); break;
    }
    DrawText(gTextBuf, 0x100, 0x1E, 0, 1, font, 0x60);
}
