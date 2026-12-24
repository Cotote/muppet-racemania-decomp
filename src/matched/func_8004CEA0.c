#include "common.h"
/* DrawLapHud - lap-race HUD for one racer (sibling of DrawRaceHud): current lap time (colour 7
 * while it equals the track record), total time and, from 2nd place on, the gap to the leader's
 * total, then lap count / laps-to-go, the race position with its suffix (or a "final lap" banner),
 * the lap/record caption, the checkpoint caption, and the two start-light sprites. The layer
 * value lives in a short `a` (a short, so the paired calls copy it into s0). */
typedef struct {
    u8 pad[0x358];
    int f358;                 /* 0x358 */
    int lap[10];              /* 0x35C */
    int laptime;              /* 0x384 */
    u8 pad388[4];
    int f38C;                 /* 0x38C */
    u8 pad390[0x43C - 0x390];
    short f43C, f43E;         /* 0x43C */
    u8 pad440[0x492 - 0x440];
    short f492, f494;         /* 0x492 */
    u8 pad496[0x4BE - 0x496];
    u8 place;                 /* 0x4BE */
    u8 laps;                  /* 0x4BF */
    u8 pad4C0[0x4C7 - 0x4C0];
    u8 f4C7;                  /* 0x4C7 */
    u8 pad4C8[0x4CA - 0x4C8];
    u8 pos;                   /* 0x4CA */
    u8 pad4CB[0x4D7 - 0x4CB];
    s8 f4D7;                  /* 0x4D7 */
    u8 pad4D8[0x504 - 0x4D8];
} Player;
typedef struct { u8 pad[8]; u16 x, y; } Win;
typedef struct { s8 o[6]; } Offs;
typedef struct { int time; u8 who, car; u16 flags; } Rec;
typedef struct { char *name; int pad; } Name;
char *txtNoLapsCompleted;
char *txtTotalTime;
char *txtDidNotFinish;
char *txtDamage;
char *txtHits;
char *txtOut;
char *txtYouBeat;
char *txtBeatYou;
char *txtNewCourse;
char *txtBestLap;
short D_800B0B22;
short D_800B0B4C, D_800B0C6A, D_800B0D60, D_800B0D8E;
s8 gSplitScreen;
extern char D_80022698[];
extern char D_800226A8[];
extern char D_800B06C8[];
extern char D_800B06D0[];
extern char D_800B06D8[];
extern Name D_800AB128[];
extern int D_800AB364[][4];
extern Name D_800AB3F4[];
extern Offs D_800B06A4;
extern short D_800B0740;
extern u16 gMusicFlags;
extern s8 D_800B07B0, D_800B07B2;
extern short gModeFlags;
extern short D_800B07E4;
extern s8 D_800B07FE;
extern s8 D_800B0801;
extern int D_800B0AF0;
extern short gNumLaps;
extern s8 D_800B0E32;
extern s8 D_800B0E38;
extern Win *D_800B0EB0[];
extern u8 D_800C1DEF;
extern Player gRacers[];
extern int gRankOrder;
extern char gTextBuf[8];
extern char D_800DFD99;
extern Rec gBestTimes[][4];
extern void sprintf(char *, char *, ...);
extern void strcpy_(char *, char *);
extern void DrawText(char *, int, int, int, int, int, int);
extern void DrawSpriteRotated(short, short, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
extern void FindCourseInGrid(int, short *, short *);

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

void DrawLapHud(Player *p) {
    short x, y;
    Win *w;
    int time, total, lead, font, place, sy;
    short i, half, yy;
    char *buf;
    short a;

    a = 0x60;
    w = D_800B0EB0[(p->f4D7 + 1) & 1];
    x = w->x;
    y = w->y;
    if (p->laptime != 0) {
        time = p->laptime;
        SplitTime(time);
        sprintf(gTextBuf, D_80022698, D_800B0D8E, D_800B0D60 / 10, D_800B0D60 % 10, D_800B0C6A, D_800B0B4C % 10);
        font = 4;
        if (!(gModeFlags & 2) && time == gBestTimes[D_800B0E38][D_800B0E32].time && (p->f38C & 0x1F) < 0x10)
            font = 7;
        DrawText(gTextBuf, x, y, 0, 0, font, a);
        DrawText(txtBestLap, x - D_800B0B22 / 2 - 8, y, 8, 2, 5, a);
    } else {
        DrawText(txtNoLapsCompleted, x, y, 0, 0, 4, 0x60);
    }
    if (p->laps == gNumLaps) {
        total = 0;
        for (i = 0; i < p->laps; i++)
            total += p->lap[i];
        SplitTime(total);
        buf = gTextBuf;
        sprintf(buf, D_80022698, D_800B0D8E, D_800B0D60 / 10, D_800B0D60 % 10, D_800B0C6A, D_800B0B4C % 10);
        DrawText(buf, x, y + 0x11, 0, 0, 4, a);
        half = D_800B0B22 / 2;
        DrawText(txtTotalTime, x - half - 8, y + 0x11, 8, 2, 5, a);
        if (p->place >= 2) {
            time = 0;
            for (i = 0; i < gNumLaps; i++)
                time += gRacers[gRankOrder].lap[i];
            SplitTime(total - time);
            buf = gTextBuf;
            sprintf(buf, D_800226A8, D_800B0D8E, D_800B0D60 / 10, D_800B0D60 % 10, D_800B0C6A, D_800B0B4C % 10);
            DrawText(buf, x + half + 8, y + 0x11, 2, 2, 7, a);
        }
    } else {
        DrawText(txtDidNotFinish, x, y + 0x11, 0, 0, 4, a);
    }
    if ((gModeFlags & 8) && p->f38C % 120 < 60) {
        buf = gTextBuf;
        sprintf(buf, D_800B06C8, p->f43C, p->f43E);
        DrawText(buf, x, y + 0x22, 0, 0, 4, a);
        DrawText(txtDamage, x - D_800B0B22 / 2 - 8, y + 0x22, 8, 2, 5, a);
    } else {
        buf = gTextBuf;
        sprintf(buf, D_800B06C8, p->f492, p->f494);
        DrawText(buf, x, y + 0x22, 0, 0, 4, a);
        DrawText(txtHits, x - D_800B0B22 / 2 - 8, y + 0x22, 8, 2, 5, a);
    }
    if ((gModeFlags & 8) && p->f4C7 == 2) {
        DrawText(txtOut, x, y - 0x18, 0, 1, 7, a);
    } else {
        Place(p, x, y - 0x18, a);
    }
    sy = 0x1E;
    if (gModeFlags & 0x10) {
        if (D_800B0AF0 % 60 < 45) {
            if (p->place == 1)
                sprintf(gTextBuf, D_800B06D0, txtYouBeat, D_800AB128[D_800B07FE].name);
            else
                sprintf(gTextBuf, D_800B06D0, D_800AB128[D_800B07FE].name, txtBeatYou);
            DrawText(gTextBuf, 0x100, 0x1E, 0, 0, 6, 0x60);
        }
        sy = 0x3C;
    }
    if (D_800B07E4 != 0 && D_800C1DEF == 1 && D_800B0801 != -1) {
        if (D_800B0AF0 % 60 < 45) {
            FindCourseInGrid(D_800B0801, &x, &y);
            buf = gTextBuf;
            sprintf(buf, D_800B06D8, txtNewCourse, D_800AB364[y][x]);
            DrawText(buf, 0x100, 0x1E, 0, 0, 6, 0x60);
        }
        sy = 0x3C;
    }
    if (gSplitScreen == 0 && (gMusicFlags & 1) && (D_800B0740 & 0xC000) == 0xC000) {
        DrawSpriteRotated(0x120, sy, 0x10, 0x10, 0, 0, (D_800B07B0 << 5) + 0x80, 0xC0, 0x1F, 0x1F, 0x80, 0x80, 0x80, 0x14, 0xE, 0x60);
        DrawSpriteRotated(0xE0, sy, 0x10, 0x10, 0, 0, (D_800B07B2 << 5) + 0x80, 0xE0, 0x1F, 0x1F, 0x80, 0x80, 0x80, 0x14, 0xE, 0x60);
    }
}
