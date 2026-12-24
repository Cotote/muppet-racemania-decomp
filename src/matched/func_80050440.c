#include "common.h"
/* DrawOptionsText - draws the 4 lines of the options/results text block at x=256, one per row, highlighting the selected row. */
typedef struct { char c[2]; } Str2;
char D_800AFF3C[2] = {0};
int D_800B01E0, D_800B01E4, D_800B01F0, D_800B01F4, txtLap, txtLaps, txtGameStatusChangedSaveGame;
char gTextR, gTextG, gTextB;
short D_800B06AE, D_800B06B0;
extern char D_800226B8[];
extern struct { short a; char pad[254]; } gSinTable[];
extern signed char D_800B07AB;
extern int D_800B07D4, gFrameCount;
extern signed char gMenuCursor;
extern char gTextBuf[];
extern u8 D_800E02B0, D_800E02B2, D_800E02B4, D_800E02B6;
extern u8 D_800E0388, D_800E0389, D_800E038B;
void sprintf(char *, char *, int, int, int);
void strcpy_(char *, int);
int strcmp(char *, int);
void DrawText(char *, short, short, int, short, short, int);

#define DRAW() \
    if (strcmp(gTextBuf, txtGameStatusChangedSaveGame) || gFrameCount % 30 < 15) { \
        short c = 1, m; \
        if (i == gMenuCursor) { \
            char v = gSinTable[D_800B07D4 & 0x1F].a / 512 - 0x21; \
            c = 0; \
            gTextR = gTextG = gTextB = v; \
            m = 0; \
        } else m = 2; \
        if (D_800B06B0 != -1) c = D_800B06B0; \
        DrawText(gTextBuf, x, y, 0, m, c, D_800B06AE); \
    }
#define RESET() \
    gTextR = gTextG = gTextB = 0x80; \
    D_800B06AE = 0x60; \
    D_800B06B0 = -1;
#define DEF() *(Str2 *)gTextBuf = *(Str2 *)D_800AFF3C;

void DrawOptionsText(void) {
    short i = 0;
    short y = 0x78 - (D_800B07AB - 1) * 8;
    short x = 0x100;

    if (D_800E02B0 & 1)
        sprintf(gTextBuf, D_800226B8, D_800B01E0, D_800E0388, D_800E0388 == 1 ? txtLap : txtLaps);
    else
        DEF()
    DRAW()
    y += 16;
    RESET()
    i++;
    if (D_800E02B2 & 1)
        sprintf(gTextBuf, D_800226B8, D_800B01E4, D_800E0389, D_800E0389 == 1 ? txtLap : txtLaps);
    else
        DEF()
    DRAW()
    y += 16;
    RESET()
    i++;
    if (D_800E02B4 & 1)
        strcpy_(gTextBuf, D_800B01F0);
    else
        DEF()
    DRAW()
    y += 16;
    RESET()
    i++;
    if (D_800E02B6 & 1)
        sprintf(gTextBuf, D_800226B8, D_800B01F4, D_800E038B, D_800E038B == 1 ? txtLap : txtLaps);
    else
        DEF()
    DRAW()
    RESET()
}
