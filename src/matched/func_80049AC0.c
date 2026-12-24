#include "names.h"
/* DrawFinalLapText - draws the lap/last-lap message: copies a 3-char template into the text buffer, appends
 * the right string (final lap / special mode / normal) and draws it at (x, y, z) in colour 0x68,0x84,0xDC.
 * Note: the buffer must be declared with a small size (<= 8) so gcc treats it as small data and
 * re-materialises its address after each call (like the original) instead of keeping it in $s0. */
typedef struct { char c[3]; } Str3;
void strcat(char *, char *);
void DrawText(char *, short, short, short, int, int, int);
char *D_800B014C;
char *D_800B0158;
char *D_800B0164;
unsigned char gTextR;
unsigned char gTextG;
unsigned char gTextB;
extern Str3 D_800B069C;
extern signed char D_800B07CC;
extern signed char D_800B07CD;
extern short D_800B0BD0;
extern short gMode;
extern short D_800B0E78;
extern short D_800B0E8A;
extern short D_800B0EA2;
extern unsigned char D_800B0EBE;
extern unsigned char gFadeDone;
extern char gTextBuf[8];

void DrawFinalLapText(short x, short y, short z) {
    char *s;

    if ((gFadeDone != 0 || D_800B0EBE != 0) && (gMode != 0 || D_800B0EA2 != 3) &&
        (D_800B0BD0 == 0 || D_800B0E78 != 6)) {
        *(Str3 *)gTextBuf = D_800B069C;
        if (D_800B07CD != 0 || D_800B07CC != 0 || (gMode == 16 && D_800B0E8A == 4)) {
            s = D_800B014C;
        } else if (gMode == 17) {
            s = D_800B0164;
        } else {
            s = D_800B0158;
        }
        strcat(gTextBuf, s);
        gTextR = 0x68;
        gTextG = 0x84;
        gTextB = 0xDC;
        DrawText(gTextBuf, x, y, z, 0, 0, 0x60);
    }
}
