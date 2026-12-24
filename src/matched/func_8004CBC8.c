#include "common.h"
/* DrawSplitHud - two-player split HUD: draws both players' lap/position panels (DrawItemIcons) at y-14 and
 * y+14 plus the item icon box (DrawSpriteRotated) while the held item index is < 8.
 * DrawLapLabel - (hidden, follows it) "LAP n" style label: text box then the formatted number. */
typedef struct {
    u8 pad[0x4BF];
    u8 f4BF;
    u8 pad4C0[0x4D4 - 0x4C0];
    s8 f4D4, f4D5, f4D6;
    u8 f4D7;
} Racer;
extern short D_800B0E10[];
char *txtLap;
extern char gTextBuf[];
extern char D_800B06B8[];
extern short gNumLaps;
extern void DrawItemIcons(short, short, Racer *, short, short);
extern void DrawSpriteRotated(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
extern void DrawText(char *, int, int, int, int, int, int);
extern void sprintf(char *, char *, ...);

void DrawSplitHud(short y, Racer *r) {
    int i;
    short x;

    x = 0x30;
    i = r->f4D7 & 1;
    DrawItemIcons(x, y - 14, r, 0, D_800B0E10[i]);
    if (r->f4D4 < 8)
        DrawSpriteRotated(x, y - 14, D_800B0E10[i] / 2, D_800B0E10[i] / 2, 0, 0, 0xC0, 0x80, 0x37, 0x37, 0x80, 0x80, 0x80,
                      0x15, 0xB, r->f4D4 == -1 ? 0x60 : 0);
    DrawItemIcons(x, y + 14, r, 1, D_800B0E10[i ^ 1]);
    if (r->f4D5 < 8)
        DrawSpriteRotated(x, y + 14, D_800B0E10[i ^ 1] / 2, D_800B0E10[i ^ 1] / 2, 0, 0, 0xC0, 0x80, 0x37, 0x37, 0x80, 0x80,
                      0x80, 0x15, 0xB, r->f4D5 == -1 ? 0x60 : 0);
}

void DrawLapLabel(short x, short y, Racer *r) {
    DrawText(txtLap, x, y, 4, 2, 5, 0x60);
    sprintf(gTextBuf, D_800B06B8, r->f4BF + 1, gNumLaps);
    DrawText(gTextBuf, x, y - 1, 1, 0, 4, 0x60);
}
