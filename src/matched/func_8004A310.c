#include "common.h"
/* DrawSpeedometer - draws the racer's speedometer/boost dials (two spinning needles scaled by the
 * current dial values, the item dial, and the boost bar filled by f48A out of 420) at the screen
 * corner given by the player's split-screen slot. Also holds the hidden helper DrawMenuItem
 * (prints a blinking HUD string, highlighted for the player it belongs to). */
typedef struct {
    u8 pad000[0x47E];
    u16 f47E;               /* 0x47E */
    u8 pad480[0xA];
    short f48A;             /* 0x48A */
    u8 pad48C[0x4B];
    s8 f4D7;                /* 0x4D7 */
} Racer;
s8 gSplitScreen;
char *txtGameStatusChangedSaveGame;
u8 gTextR, gTextG, gTextB;
short D_800B06AE;
short D_800B06B0;
extern short D_800B0E10[];
extern short D_800B07BE, D_800B07C6;
extern short D_800B07B8, D_800B07BA, D_800B07BC;
extern short D_800B07C0, D_800B07C2, D_800B07C4;
extern int gFrameCount;
extern int D_800B07D4;
extern s8 gMenuCursor[];
extern short gSinTable[];
extern int DrawSpriteRotated(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
extern int DrawSprite(int, int, int, int, int, int, int, int, int, int, int, int);
extern int strcmp(char *, char *);
extern int DrawText(char *, int, int, int, int, int, int);

static inline int Top(int y, int h, int half) {
    return y - (h - half);
}

void DrawSpeedometer(Racer *r) {
    int y;
    short t;
    short k;
    short *d;
    short x;
    short s;
    short h;
    u16 base;
    int unused[2]; /* reserves 8 bytes of stack in the original */

    base = 0x1D0;
    t = 0x30;
    if (gSplitScreen == 1 && r->f4D7 == gSplitScreen)
        t = 0xC0;
    k = r->f4D7 & 1;
    d = &D_800B0E10[k];
    x = base + r->f47E;
    s = *d * (D_800B07BE << 5) / 16384;
    y = t;
    DrawSpriteRotated(x, y - 0xE, s, s, 0, (gFrameCount & 0x3F) << 6, 0xA0, 0xC0, 0x1F, 0x1F,
                  D_800B07B8, D_800B07BA, D_800B07BC, 0x15, 0xE, 0x20);
    s = *d * (D_800B07C6 << 5) / 16384;
    DrawSpriteRotated(x, y - 0xE, s, s, 0, 0xFFF - ((gFrameCount & 0x3F) << 6), 0xA0, 0xC0, 0x1F, 0x1F,
                  D_800B07C0, D_800B07C2, D_800B07C4, 0x15, 0xE, 0x20);
    s = D_800B0E10[k ^ 1];
    DrawSpriteRotated(x, y | 0xE, (s << 6) / 96, s * 45 / 96, 0, 0, 0x40, 0x80, 0x3F, 0x2C,
                  0x80, 0x80, 0x80, 0x15, 9, 0x60);
    x = base + 0x60 - r->f47E;
    DrawSprite(x - 0xC, y - 0x13, 0, 0xC0, 0x18, 0x23, 0x80, 0x80, 0x80, 0x14, 0xC, 0x20);
    DrawSprite(x - 0x11, y - 0x13, 0x18, 0xC0, 0x22, 0x25, 0x80, 0x80, 0x80, 0x14, 0xC, 0x60);
    h = r->f48A * 34 / 420;
    if (h > 0)
        DrawSprite(x - 0xF, Top(y, h, 0x11), 0x60, 0x22 - h, 0x1E, h, 0x80, 0x80, 0x80, 0x15, 3, 0x60);
}

void DrawMenuItem(char *str, short x, short y, short who, u8 pal) {
    short font, mode;
    s8 c;

    if (strcmp(str, txtGameStatusChangedSaveGame) != 0 || gFrameCount % 30 < 15) {
        if (who == gMenuCursor[pal * 2]) {
            c = gSinTable[(D_800B07D4 & 0x1F) << 7] / 512 - 0x21;
            gTextR = gTextG = gTextB = c;
            font = 0;
            mode = 0;
        } else {
            font = 1;
            mode = 2;
        }
        if (D_800B06B0 != -1)
            font = D_800B06B0;
        DrawText(str, x, y, 0, mode, font, D_800B06AE);
    }
    gTextR = gTextG = gTextB = 0x80;
    D_800B06AE = 0x60;
    D_800B06B0 = -1;
}
