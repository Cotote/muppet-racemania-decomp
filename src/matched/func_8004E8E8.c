#include "common.h"
/* DrawWeaponSelect - weapon/pickup selector: four panels around (0x100, y) with the selected one flashing, the score text,
 * and two jittering coloured sparkles on the selected panel. PANEL is a macro that sets the shared x / y2. */
typedef struct {
    u8 pad[0x446];
    short score;              /* 0x446 */
    u8 pad448[0x4D7 - 0x448];
    s8 team;                  /* 0x4D7 */
    u8 pad4D8[2];
    s8 sel;                   /* 0x4DA */
} Player;
s8 gSplitScreen;
extern char D_800B06E0[];
extern short D_800B07F8;
extern s8 *gRandomBytes;
extern int gCountdown;
extern char gTextBuf[];
extern void DrawSpriteScaled(int, int, int, int, int, int, int, int, int, int, int, int, int, int);
extern void DrawSpriteRotated(int x, int y, short w, short h, int flip, u16 rot, u16 u, u16 v, u16 tw, u16 th, short r, short g, short b, u16 tex, u16 clut, u16 mode);
extern void sprintf(char *, char *, ...);
extern void DrawText(char *, int, int, int, int, int, int);

#define PANEL(n, X, Y, u, v) {                                          \
    c = 0x40;                                                            \
    if (p->sel == n) c = *gRandomBytes++ / 8 + 0x80;                       \
    x = X;                                                               \
    y2 = Y;                                                              \
    DrawSpriteScaled(x - 16, y2 - 12, 0x20, 0x18, u, v, 0x20, 0x18, c, c, c, 5, 0, 0x60); \
}

void DrawWeaponSelect(Player *p) {
    short y;
    short y2;
    short x;
    short bx;
    short r, g, b;
    short c;
    int sx, sy;

    if (gCountdown != 0 && gCountdown < D_800B07F8) {
        bx = 0x100;
        if (gSplitScreen == 0 || p->team == 0) y = 0x3C;
        else y = 0xB4;
        PANEL(0, bx - 32, y, 0, 0);
        PANEL(1, bx, y - 0x15, 0x20, 0);
        PANEL(2, bx + 32, y, 0, 0x18);
        PANEL(3, bx, y + 0x15, 0x20, 0x18);
        sprintf(gTextBuf, D_800B06E0, p->score);
        DrawText(gTextBuf, x, y, 0, 0, 4, 0x60);
        if (p->sel & 1) {
            if (p->sel == 1) y2 = y - 0x15;
        } else {
            if (p->sel == 0) x -= 0x20;
            else x += 0x20;
            y2 = y;
        }
        switch (p->sel) {
        case 0: r = 0xDC; g = 0x60; b = 0xBC; break;
        case 1: r = 0x10; g = 0xA4; b = 0x60; break;
        case 2: r = 0xDC; g = 0x50; b = 0x28; break;
        case 3: r = 0x68; g = 0x84; b = 0xDC; break;
        }
        r /= 2;
        g /= 2;
        b /= 2;
        sx = x;
        {
            int jx, jy;
            jx = sx;
            if ((u8)*gRandomBytes++ < 0x80) jx--;
            sy = y2;
            jy = sy;
            if ((u8)*gRandomBytes++ < 0x80) jy--;
            DrawSpriteRotated(jx, jy, 0x10, 0x10, 0, (u8)*gRandomBytes++ * 16, 0x80, 0xC0, 0xF, 0xF, r, g, b, 0x15, 0xE, 0x20);
        }
        {
            int jx, jy;
            jx = sx;
            if ((u8)*gRandomBytes++ < 0x80) jx--;
            jy = sy;
            if ((u8)*gRandomBytes++ < 0x80) jy--;
            DrawSpriteRotated(jx, jy, 0x10, 0x10, 0, (u8)*gRandomBytes++ * 16, 0x80, 0xC0, 0xF, 0xF, r, g, b, 0x15, 0xE, 0x20);
        }
    }
}
