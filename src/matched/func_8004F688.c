/* verify-rodata: 0x8002296C */
#include "common.h"
/* DrawRacerHud - per-racer HUD dispatcher: the item box frame, then (while the race is on) the
 * panel for the game mode gMode (forced to 15 on track 30 and 99 in replays): lap/place/item
 * panels via the DrawPickupBanner .. DrawItemCounters helpers, the race-position digit with its suffix
 * (Place), the time-trial line (TrialLine, an inline copy of DrawChickenCount) and the sibling HUDs
 * DrawLapHud / DrawRaceHud / DrawTimeHud. `mode` is reused as the place layer. */
typedef struct {
    u8 pad[0x4AC];
    u8 f4AC;                  /* 0x4AC */
    u8 pad4AD[0x4BE - 0x4AD];
    u8 place;                 /* 0x4BE */
    u8 laps;                  /* 0x4BF */
    u8 pad4C0;
    u8 f4C1;                  /* 0x4C1 */
    u8 pad4C2[0x4C6 - 0x4C2];
    u8 f4C6;                  /* 0x4C6 */
    u8 f4C7;                  /* 0x4C7 */
    u8 pad4C8[0x4CA - 0x4C8];
    u8 pos;                   /* 0x4CA */
    u8 pad4CB[0x4D7 - 0x4CB];
    s8 f4D7;                  /* 0x4D7 */
    u8 pad4D8[0x4F9 - 0x4D8];
    u8 f4F9;                  /* 0x4F9 */
    u8 pad4FA[0x504 - 0x4FA];
} Player;
typedef struct { u16 x0, y0, x1, y1, x, y; } Win;
typedef struct { s8 o[6]; } Offs;
typedef struct { char *name; int pad; } Name;
char *txtLap;
char *txtWinner;
char *txtLoser;
char *txtOutOfTime;
char *txtTokensCollected;
char *txtStarsCollected;
char *txtFoodCollected;
char *txtDoozerRescued;
char *txtMovieCollected;
s8 gSplitScreen;
extern short gSinTable[];
extern short D_800A8848[][3];
extern Name D_800AB3F4[];
extern Offs D_800B06A4;
extern char D_800B06B8[];
extern char D_800B06E0[];
extern char D_800B06E4[];
extern u16 gModeFlags;
extern short D_800B07E6;
extern short D_800B07F8;
extern s8 D_800B0803;
extern short D_800B0A64;
extern int gRaceTime;
extern short gEvent;
extern short D_800B0BD0;
extern int gCountdown;
extern short gNumExtraRacers;
extern short gMode;
extern int gFrameCount;
extern short gNumLaps;
extern short gNumRacers;
extern Win *D_800B0EB0[];
extern s8 D_800B0EBD;
extern int gCourse;
extern Player gRacers[];
extern char gTextBuf[8];
extern char D_800DFD99;
extern void DrawSprite(int, int, int, int, int, int, int, int, int, int, int, int);
extern void DrawSpriteRotated(short, short, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
extern void DrawText(char *, int, int, int, int, int, int);
extern void DrawPickupBanner(Player *);
extern void DrawDamageGauge(short, short, Player *, int);
extern void DrawSpeedometer(Player *);
extern void DrawSplitHud(short, Player *);
extern void DrawLapHud(Player *);
extern void DrawRaceHud(Player *, Win *);
extern void DrawTimeHud(Player *, Win *);
extern void DrawWeaponSelect(Player *);
extern void DrawItemCounters(Player *);
extern void strcpy_(char *, char *);
extern void sprintf(char *, char *, ...);

#define PANEL_Y(p, w) ((gSplitScreen == 0 || (p)->f4D7 == 0) ? (w)->y0 + 0x2D : (w)->y1 - 0x2D)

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

static inline void TrialLine(Player *p, Win *w) {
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

/* a helper that returns its string is what makes GCC copy the pointer before the colour test (name is a guess) */
static inline char *CountText(char *s, int n) {
    sprintf(s, D_800B06E0, n);
    return s;
}

void DrawRacerHud(Player *p) {
    Win *w;
    short x, y, mode, i;
    int sx, a;
    u16 t;
    short *c;
    char *str;
    u16 k;
    int col;

    if (p->f4F9 & 0x7F) {
        if (gCountdown != 0) {
            if (gSplitScreen != 0) {
                y = 0x8E;
                if (p->f4D7 == 0)
                    y = 0x62;
            }
            else
                y = 0xB4;
        } else if (gSplitScreen != 0) {
            y = 0x94;
            if (p->f4D7 == 0)
                y = 0x1C;
        } else {
            y = 0x3C;
        }
        DrawSprite(0xED, y - 0xC, 0x80, 0x40, 0x25, 0x18, 0x80, 0x80, 0x80, 0x15, 6, 0x60);
    }
    if (gCountdown >= D_800B07F8)
        return;
    if (gMode == 1)
        DrawWeaponSelect(p);
    if (gCountdown > 0)
        return;
    w = D_800B0EB0[(p->f4D7 + 1) & 1];
    mode = gMode;
    if (gCourse == 0x1E && mode != 14)
        mode = 15;
    else if (D_800B0BD0 != 0)
        mode = 99;
    switch (mode) {
    case 0:
        break;
    case 14:
        DrawPickupBanner(p);
        DrawSplitHud(0x2D, p);
        DrawSpeedometer(p);
        break;
    case 11:
        DrawPickupBanner(p);
        DrawSplitHud(0x2D, p);
        DrawSpeedometer(p);
        DrawItemCounters(p);
        break;
    case 1:
        if (p->f4C7 != 0) {
            if (gModeFlags & 0x10)
                DrawText(p->place == 1 ? txtWinner : txtLoser, 0x100, 0x78, 0, 1, 4, 0x60);
            else
                DrawLapHud(p);
            break;
        }
        DrawPickupBanner(p);
        mode = (p->laps != 0 || p->f4C1 == 0) ? 0x60 : 0;
        if (gSplitScreen == 1) {
            x = 0x30;
            if (p->f4D7 == 0)
                y = w->y1 - 0x18;
            else
                y = w->y0 + 0x18;
        } else {
            x = w->x;
            y = w->y0 + 0x20;
        }
        Place(p, x, y, mode);
        y = PANEL_Y(p, w);
        DrawSplitHud(y, p);
        if (gSplitScreen == 1) {
            x = 0x68;
            if (p->f4D7 == 0)
                y -= 0xE;
            else
                y += 0xE;
        } else {
            x = 0x30;
            y = 0xD2;
        }
        DrawText(txtLap, x, y, 4, 2, 5, 0x60);
        sprintf(gTextBuf, D_800B06B8, p->laps + 1, gNumLaps);
        DrawText(gTextBuf, x, y - 1, 1, 0, 4, 0x60);
        if (gModeFlags & 8) {
            if (gSplitScreen == 1) {
                x = 0x68;
                if (p->f4D7 == 0)
                    y = w->y1 - 0x18;
                else
                    y = w->y0 + 0x18;
            } else {
                x = 0x30;
                y = 0xB4;
            }
            DrawDamageGauge(x, y, p, 1);
        }
        DrawSpeedometer(p);
        break;
    case 3:
        if (p->f4C7 != 0) {
            DrawTimeHud(p, w);
            break;
        }
        if (gSplitScreen != 0) {
            DrawPickupBanner(p);
            if (gSplitScreen != 0) {
                x = 0x30;
                mode = p->f4C6 != 0 ? 0x60 : 0;
                if (p->f4D7 == 0)
                    y = w->y1 - 0x18;
                else
                    y = w->y0 + 0x18;
                Place(p, x, y, mode);
            }
        }
        DrawSpeedometer(p);
        DrawSplitHud(PANEL_Y(p, w), p);
        break;
    case 7:
        DrawPickupBanner(p);
        DrawSplitHud(PANEL_Y(p, w), p);
        if (p->f4C7 == 0)
            DrawSpeedometer(p);
        DrawDamageGauge(0x30, w->y1 - 0x1E, p, 1);
        if (gNumExtraRacers != 0) {
            k = 0x30;
            x = 0x100 - (gNumExtraRacers - 1) * k / 2;
            for (i = 0; i < gNumExtraRacers; i++) {
                DrawDamageGauge(x, 0xD2, &gRacers[gNumRacers + i], 0);
                x += k;
            }
        }
        break;
    case 2:
        if (p->f4C7 != 0) {
            DrawRaceHud(p, w);
            break;
        }
        DrawPickupBanner(p);
        DrawSplitHud(PANEL_Y(p, w), p);
        DrawSpeedometer(p);
        if (gSplitScreen == 1) {
            if (p->f4D7 == 0)
                y = w->y1 - 0x18;
            else
                y = w->y0 + 0x18;
        } else {
            y = w->y1 - 0x20;
        }
        DrawDamageGauge(0x30, y, p, 1);
        break;
    case 20:
        if (p->f4C7 != 0) {
            TrialLine(p, w);
            break;
        }
        DrawPickupBanner(p);
        DrawSplitHud(PANEL_Y(p, w), p);
        DrawSpeedometer(p);
        y = 0x8F;
        if (p->f4D7 == 0)
            y = 0x60;
        t = (gFrameCount & 0x3F) << 6;
        c = D_800A8848[(short)((0x1091 - t) & 0xFFF) / 293];
        DrawSpriteRotated(0x30, y, 0xC, 0xC, 0, (gSinTable[t] / 128) & 0xFFF, c[0], c[1], c[2], 0x1F, 0x80, 0x80, 0x80, 0x14, 7, 0x60);
        str = gTextBuf;
        DrawText(CountText(str, p->f4AC), 0x50, y, 2, 1, p->f4AC == 0 ? 7 : 5, 0x60);
        break;
    case 10:
        if (D_800B07E6 != 0) {
            col = 5;
            switch (D_800B0803) {
            case 0:
                strcpy_(gTextBuf, txtOutOfTime);
                col = 7;
                break;
            case 1:
                strcpy_(gTextBuf, txtTokensCollected);
                break;
            case 2:
                strcpy_(gTextBuf, txtStarsCollected);
                break;
            case 4:
                strcpy_(gTextBuf, txtFoodCollected);
                break;
            case 8:
                strcpy_(gTextBuf, txtDoozerRescued);
                break;
            case 16:
                strcpy_(gTextBuf, txtMovieCollected);
                break;
            }
            DrawText(gTextBuf, 0x100, 0x1E, 0, 1, col, 0x60);
        } else if (gModeFlags & 0x40) {
            TrialLine(p, w);
        } else if (gEvent == 2 || (gModeFlags & 1)) {
            DrawRaceHud(p, w);
        } else if (gEvent == 3) {
            DrawTimeHud(p, w);
        } else if (D_800B0A64 == 0) {
            DrawLapHud(p);
        }
        break;
    }
}
