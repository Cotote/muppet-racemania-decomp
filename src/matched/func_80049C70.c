#include "common.h"
/* DrawPrompt - draws the "press start"/"pause" style prompt at (x, y) when the game is waiting for
 * input (not during a race, unless paused/finished): picks one of two prompt strings and prints it with
 * a 2-char prefix in colour (0x10, 0xA4, 0x60).
 * DrawPlaceNumber - draws a race position "n" plus its suffix ("st", "nd", ...) at (x, y). */
typedef struct { char s[3]; } Str3;
extern u8 gFadeDone;
extern u8 D_800B0EBE;
extern s8 D_800B07CE, D_800B07CD, D_800B07CC, D_800B07CB;
extern short D_800B0BD0;
extern short D_800B0E78;
extern short gMode;
extern short D_800B0EA2;
extern s8 D_800B0DCE, D_800B0DCF;
extern short D_800B0E8A;
extern Str3 D_800B06A0;
extern char gTextBuf[];
char *D_800B0170;
char *D_800B017C;
u8 gTextR;
u8 gTextG;
u8 gTextB;
typedef struct { char *name; int pad; } Suffix;
typedef struct { s8 o[6]; } Offs;
extern Offs D_800B06A4;
extern Suffix D_800AB3F4[];
extern void strcat(char *, char *);
extern void strcpy_(char *, char *);
extern void DrawText(char *, int, int, int, int, int, int);

void DrawPrompt(short x, short y, short z) {
    if (gFadeDone == 0 && D_800B0EBE == 0)
        return;
    if (D_800B07CE == 0) {
        if (D_800B07CD == 0) {
            if (D_800B07CC == 0 && D_800B07CB == 0) {
                if (D_800B0BD0 != 0 &&
                    (D_800B0E78 == 0 || D_800B0E78 == 4 || D_800B0E78 == 7 || D_800B0E78 == 12))
                    return;
                if (gMode == 0 &&
                    (D_800B0EA2 == 0 || D_800B0EA2 == 4 || (u16)(D_800B0EA2 - 11) < 2))
                    return;
            }
        }
    }
    *(Str3 *)gTextBuf = D_800B06A0;
    if (D_800B07CD != 0 || D_800B07CC != 0 || (D_800B07CB == 2 && (D_800B0DCE != 0 || D_800B0DCF != 0)) ||
        (gMode == 0x10 && D_800B0E8A == 4))
        strcat(gTextBuf, D_800B017C);
    else
        strcat(gTextBuf, D_800B0170);
    gTextR = 0x10;
    gTextG = 0xA4;
    gTextB = 0x60;
    DrawText(gTextBuf, x, y, z, 0, 0, 0x60);
}

void DrawPlaceNumber(short x, short y, short n, short a) {
    Offs offs = D_800B06A4;  /* { 0x11, 0x13, 0x13, 0x13, 0x13, 0x11 } */

    gTextBuf[0] = n + '0';
    gTextBuf[1] = 0;
    DrawText(gTextBuf, x, y, 0, 1, 7, a);
    strcpy_(gTextBuf, D_800AB3F4[n - 1].name);
    DrawText(gTextBuf, x + offs.o[n - 1], y - 5, 0, 2, 4, a);
}
