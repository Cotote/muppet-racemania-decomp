#include "names.h"
/* DrawRecordsScreen - time-trial / records screen draw (plus the four small sprite helpers that follow it
 * in the same object: DrawSpinIcon1, DrawSpinIcon2, DrawRockIcon, DrawAnimatedIcon).
 * Draws a 4x7 grid of track/mode cells from the records table gBestTimes[track][mode] (locked "?" cells,
 * "_" / "*" markers by flag bits, blinking cursor at D_800B07FA/D_800B07FC), then a detail panel for the
 * selected cell: eight medal/requirement rows driven by flag bits, the best time formatted as
 * m:ss.cc via sprintf (also stored to D_800B0D8E/D_800B0D60/D_800B0B4C/D_800B0C6A), and the record
 * holder's character/vehicle names; finally three bonus boxes from D_800E02B0..B5.
 * Notes: x0 is a spilled pseudo (lives at 0x40(sp)); xstep is a constant pseudo with no hard reg, so
 * reload rematerialises 18 in $t5 for the mult; the "?", "_", "*" strings are declared incomplete
 * before use and defined after, so they stay .sdata (gp loads) but GCC treats their address as
 * expensive (cse keeps it in a register); the empty-looking flags loop is needed for the pointer loop.
 * Matches byte-for-byte with: GCC 2.7.2 -O2 -G8, maspsx 2.56, GNU as -G0
 * verify.py: EXACT DrawRecordsScreen: all 6412 bytes identical at 0x8004A878
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct { int time; u8 unk4; u8 unk5; u16 flags; } Record;
typedef struct { char *name; int unk4; } NameEnt;
typedef struct { s8 unk0; u8 pad[11]; } Ent12;
typedef struct { char c[2]; } Str2;
typedef struct { short x, y, z; } SVec;

void DrawText(char *s, int x, int y, int a3, int a4, int a5, int a6);
void DrawSprite(int, int, int, int, int, int, int, int, int, int, int, int);
void DrawSpriteScaled(int, int, int, int, int, int, int, int, int, int, int, int, int, int);
void DrawSpriteRotated(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
char *strcpy_(char *, char *, int);
int sprintf(char *, char *, ...);
void DrawPrompt(int, int, int);

extern char D_800AFF3C[];
extern char D_800B06AC[];
extern char D_800B06B4[];
char *D_800B0184;
char *D_800B0190;
char *D_800B0194;
char *D_800B01A0;
char *D_800B01AC;
char *D_800B01B8;
char *D_800B01C4;
char *D_800B01D0;
char *txtBestTime;
char *txtBestLap;
char *txtSelectCourse;
char *txtBattle;
char *txtRaceA;
char *txtRaceB;
short D_800B07FA;
short D_800B07FC;
short D_800B0B4C;
short D_800B0C6A;
short D_800B0D60;
short D_800B0D8E;

extern char D_80022698[];
extern SVec D_800A8848[];
extern short gSinTable[];
extern NameEnt D_800AB128[];
extern char *D_800AB2A4[];
extern char *D_800AB364[][4];
extern s8 gCourseGrid[][4];
extern Ent12 D_800ACB3C[];
extern char D_800B06B8[];
extern char D_800B06C0[];
extern char D_800B06C4[];
extern int D_800B07D4;
extern int gFrameCount;
extern char gTextBuf[];
extern Record gBestTimes[][4];
extern u8 D_800E02B0[];
extern u8 D_800E02B1[];
extern u8 D_800E02B2[];
extern u8 D_800E02B3[];
extern u8 D_800E02B4[];
extern u8 D_800E02B5[];
extern s8 D_800E02B8;

#define BUF gTextBuf
#define CPY(d, s) (*(Str2 *)(d) = *(Str2 *)(s))

void DrawRecordsScreen(void) {
    s8 flags[8];
    short x0;
    short y0;
    short step;
    short xstep;
    short cx, cy;
    short px, py;
    u16 fl;
    u16 f2;
    s8 has;
    s8 t;
    int bit;
    int n;
    int k;
    char *str;
    int tm;
    short xx;

    xx = 0x80;
    DrawText(txtSelectCourse, xx, 0x30, 0, 2, 4, 0x60);
    step = 13;
    xstep = 18;
    x0 = 0x65;
    y0 = 0x3D;
    if (D_800B07D4 % 30 < 15) {
        cx = D_800B07FA;
        cy = D_800B07FC;
        px = x0 + cx * xstep;
        py = y0 + cy * step;
        fl = gBestTimes[cy][cx].flags;
        if ((fl & 0x1FF) == 0x1FF) {
            DrawSprite(px - 13, py - 8, 0x40, 0, 0x18, 0x10, 0x80, 0x80, 0x80, 0x15, 0xB, 0x60);
        } else {
            if (!(fl & 1)) {
                CPY(gTextBuf, D_800AFF3C);
            } else {
                strcpy_(BUF, (fl & 0x127) == 0x127 ? D_800B06AC : D_800B06B4, fl);
            }
            DrawText(BUF, px, py, 0, 0, 4, 0x60);
        }
    }
    py = y0;
    for (cy = 0; cy < 7; cy++, py += step) {
        px = x0;
        for (cx = 0; cx < 4; cx++) {
            if (cy != D_800B07FC || cx != D_800B07FA) {
                f2 = gBestTimes[cy][cx].flags;
                if ((f2 & 0x1FF) == 0x1FF) {
                    DrawSpriteScaled(px - 10, py - 6, 0x12, 0xC, 0x40, 0, 0x17, 0xF, 0x80, 0x80, 0x80, 0x15, 0xB, 0x60);
                } else {
                    if (!(f2 & 1)) {
                        CPY(gTextBuf, D_800AFF3C);
                        n = 6;
                    } else if ((f2 & 0x127) == 0x127) {
                        CPY(gTextBuf, D_800B06AC);
                        n = 5;
                    } else {
                        CPY(gTextBuf, D_800B06B4);
                        n = 7;
                    }
                    DrawText(BUF, px, py, 0, 2, n, 0x60);
                }
            }
            px += xstep;
        }
    }
    py += step;
    DrawSprite(0x73, py - 8, 0x40, 0, 0x18, 0x10, 0x80, 0x80, 0x80, 0x15, 0xB, 0x60);
    py += step;
    sprintf(BUF, D_800B06B8, D_800E02B8, 0x1F);
    step = 17;
    x0 = 0x140;
    DrawText(BUF, 0x80, py, 0, 2, 4, 0x60);

    y0 = 0x30;
    cx = D_800B07FA;
    cy = D_800B07FC;
    has = gBestTimes[cy][cx].flags & 1;
    if (gBestTimes[cy][cx].flags & 1) {
        str = D_800AB364[cy][cx];
    } else {
        str = D_800AFF3C;
    }
    DrawText(str, x0, y0, 0, 2, 4, 0x60);
    y0 += step;
    if (!has) {
        py = y0 + step + step / 2;
        DrawText(D_800AFF3C, x0, py, 0, 1, 7, 0x60);
        py = y0 + step * 4;
        DrawText(D_800B06AC, x0 - 16, py, 0, 0, 5, 0);
        DrawSprite(x0 + 2, py - 8, 0x40, 0, 0x18, 0x10, 0x80, 0x80, 0x80, 0x15, 0xB, 0);
    } else {
        flags[0] = 1;
        flags[1] = cy < 6 && cx == 2;
        flags[2] = cy < 6;
        flags[3] = 1;
        flags[4] = 1;
        flags[5] = 1;
        flags[6] = 1;
        t = gCourseGrid[cy][cx];
        flags[7] = t != -1 && D_800ACB3C[t].unk0 != -1;
        for (k = 0; k < 8; k++) {
            bit = flags[k];
        }
        step = 17;
        py = y0;
        px = x0 - 16;
        if (flags[0]) {
            bit = (gBestTimes[cy][cx].flags >> 1) & 1;
            DrawText(bit ? D_800B06AC : D_800B06B4, px, py, 0, 0, bit ? 5 : 7, 0x60);
        }
        DrawText(D_800B0184, px - 12, py, 8, 2, 6, flags[0] ? 0x60 : 0);
        py += step;
        if (flags[1]) {
            bit = (gBestTimes[cy][cx].flags >> 8) & 1;
            DrawText(bit ? D_800B06AC : D_800B06B4, px, py, 0, 0, bit ? 5 : 7, 0x60);
        }
        DrawText(D_800B0190, px - 12, py, 8, 2, 6, flags[1] ? 0x60 : 0);
        py += step;
        if (flags[2]) {
            bit = (gBestTimes[cy][cx].flags >> 5) & 1;
            DrawText(bit ? D_800B06AC : D_800B06B4, px, py, 0, 0, bit ? 5 : 7, 0x60);
        }
        DrawText(D_800B0194, px - 12, py, 8, 2, 6, flags[2] ? 0x60 : 0);
        py += step;
        if (flags[3]) {
            bit = (gBestTimes[cy][cx].flags >> 2) & 1;
            DrawText(bit ? D_800B06AC : D_800B06B4, px, py, 0, 0, bit ? 5 : 7, 0x60);
        }
        DrawText(D_800B01A0, px - 12, py, 8, 2, 6, flags[3] ? 0x60 : 0);
        py += step;
        DrawText(D_800B06AC, px, py, 0, 0, 5, (gBestTimes[cy][cx].flags & 0x127) == 0x127 ? 0x60 : 0);
        py = y0;
        px = x0 + 16;
        if (flags[4]) {
            bit = (gBestTimes[cy][cx].flags >> 4) & 1;
            DrawText(bit ? D_800B06AC : D_800B06B4, px, py, 0, 0, bit ? 5 : 7, 0x60);
        }
        DrawText(D_800B01AC, px + 12, py, 2, 2, 6, flags[4] ? 0x60 : 0);
        py += step;
        if (flags[5]) {
            bit = (gBestTimes[cy][cx].flags >> 3) & 1;
            DrawText(bit ? D_800B06AC : D_800B06B4, px, py, 0, 0, bit ? 5 : 7, 0x60);
        }
        DrawText(D_800B01B8, px + 12, py, 2, 2, 6, flags[5] ? 0x60 : 0);
        py += step;
        if (flags[6]) {
            bit = (gBestTimes[cy][cx].flags >> 7) & 1;
            DrawText(bit ? D_800B06AC : D_800B06B4, px, py, 0, 0, bit ? 5 : 7, 0x60);
        }
        DrawText(D_800B01C4, px + 12, py, 2, 2, 6, flags[6] ? 0x60 : 0);
        py += step;
        if (flags[7]) {
            bit = (gBestTimes[cy][cx].flags >> 6) & 1;
            DrawText(bit ? D_800B06AC : D_800B06B4, px, py, 0, 0, bit ? 5 : 7, 0x60);
        }
        DrawText(D_800B01D0, px + 12, py, 2, 2, 6, flags[7] ? 0x60 : 0);
        py += step;
        DrawSprite(px - 14, py - 8, 0x40, 0, 0x18, 0x10, 0x80, 0x80, 0x80, 0x15, 0xB,
                      (gBestTimes[cy][cx].flags & 0x1FF) == 0x1FF ? 0x60 : 0);
    }
    y0 += step * 5;
    x0 = 0x140;
    if (!has) {
        DrawText(D_800AFF3C, x0, y0, 0, 0, 4, 0x60);
        DrawText(D_800AFF3C, x0, y0 + 17, 0, 2, 4, 0x60);
        DrawText(D_800AFF3C, x0, y0 + 28, 0, 2, 4, 0x60);
    } else {
        if ((cy < 6 && cx < 2) || (cy == 6 && cx != 1)) {
            str = txtBestLap;
        } else {
            str = txtBestTime;
        }
        DrawText(str, x0 - 2, y0, 8, 2, 6, 0x60);
        tm = gBestTimes[cy][cx].time / 3;
        D_800B0D8E = tm / 6000;
        D_800B0D60 = tm / 100 - tm / 6000 * 60;
        D_800B0B4C = tm % 100;
        D_800B0C6A = D_800B0B4C / 10;
        sprintf(BUF, D_80022698, D_800B0D8E, D_800B0D60 / 10, D_800B0D60 % 10, D_800B0C6A, D_800B0B4C % 10);
        DrawText(BUF, x0 + 2, y0, 2, 0, 4, 0x60);
        DrawText(D_800AB128[gBestTimes[cy][cx].unk4].name, 0x180, y0 + 17, 0, 2, 4, 0x60);
        DrawText(D_800AB2A4[gBestTimes[cy][cx].unk5], 0x180, y0 + 28, 0, 2, 4, 0x60);
    }
    y0 = 0xD2;
    DrawPrompt(0x100, 0x1E, 0);
    xx = 0x80;
    if (D_800E02B0[0] & 1) {
        DrawText(txtRaceA, xx, y0 - 14, 0, 2, 1, 0x60);
        if (D_800E02B0[0] & 2) {
            if (D_800E02B1[0] >= 30) {
                DrawSprite(xx - 13, y0 - 8, 0x40, 0, 0x18, 0x10, 0x80, 0x80, 0x80, 0x15, 0xB, 0x60);
            } else {
                DrawText(D_800B06C0, xx, y0, 0, 0, 4, 0x60);
            }
        } else {
            DrawText(D_800B06C4, xx, y0, 0, 0, 4, 0x60);
        }
    } else {
        DrawText(D_800AFF3C, xx, y0, 0, 0, 6, 0x60);
    }
    xx = 0x100;
    if (D_800E02B4[0] & 1) {
        DrawText(txtBattle, xx, y0 - 14, 0, 2, 1, 0x60);
        if (D_800E02B4[0] & 2) {
            if (D_800E02B5[0] >= 20) {
                DrawSprite(xx - 13, y0 - 8, 0x40, 0, 0x18, 0x10, 0x80, 0x80, 0x80, 0x15, 0xB, 0x60);
            } else {
                DrawText(D_800B06C0, xx, y0, 0, 0, 4, 0x60);
            }
        } else {
            DrawText(D_800B06C4, xx, y0, 0, 0, 4, 0x60);
        }
    } else {
        DrawText(D_800AFF3C, xx, y0, 0, 0, 6, 0x60);
    }
    xx = 0x180;
    if (D_800E02B2[0] & 1) {
        DrawText(txtRaceB, xx, y0 - 14, 0, 2, 1, 0x60);
        if (D_800E02B2[0] & 2) {
            if (D_800E02B3[0] >= 30) {
                DrawSprite(xx - 13, y0 - 8, 0x40, 0, 0x18, 0x10, 0x80, 0x80, 0x80, 0x15, 0xB, 0x60);
            } else {
                DrawText(D_800B06C0, xx, y0, 0, 0, 4, 0x60);
            }
        } else {
            DrawText(D_800B06C4, xx, y0, 0, 0, 4, 0x60);
        }
    } else {
        DrawText(D_800AFF3C, xx, y0, 0, 0, 6, 0x60);
    }
}

void DrawSpinIcon1(short a0, short a1, short a2, short a3) {
    DrawSpriteRotated(a0, a1, a2 * 42 / 80, a2 * 42 / 80, 0, (gFrameCount & 0x3F) << 6, 0x40, 0x56, 0x29, 0x29, 0x80, 0x80, 0x80, 0x15, 5, a3);
}

void DrawSpinIcon2(short a0, short a1, short a2, short a3) {
    DrawSpriteRotated(a0, a1, a2 * 20 / 96, a2 * 56 / 96, 0, (gFrameCount & 0x3F) << 6, 0xC0, 0xC0, 0x13, 0x37, 0x80, 0x80, 0x80, 0x15, 0xF, a3);
}

void DrawRockIcon(short a0, short a1, short a2, short a3) {
    DrawSpriteRotated(a0, a1, a2 * 40 / 128, a2 * 62 / 128, 0, (gSinTable[(gFrameCount & 0xF) << 8] / 128) & 0xFFF, 0x40, 0x82, 0x27, 0x3D, 0x80, 0x80, 0x80, 0x14, 9, a3);
}

void DrawAnimatedIcon(short a0, short a1, short a2, short a3, short a4) {
    int ang = (gFrameCount & 0x3F) << 6;
    int a = ang;
    SVec *v;
    if (a4 != 0) {
        a = 4095 - ang;
    }
    v = &D_800A8848[(short)((a + 0x92) & 0xFFF) / 293];
    DrawSpriteRotated(a0, a1, a2 / 2, a2 / 2, 0, (gSinTable[ang & 0xFFF] / 128) & 0xFFF, v->x, v->y, v->z, 0x1F, 0x80, 0x80, 0x80, 0x14, 7, a3);
}

char D_800AFF3C[2] = "?";
char D_800B06AC[2] = "_";
char D_800B06B4[2] = "*";
