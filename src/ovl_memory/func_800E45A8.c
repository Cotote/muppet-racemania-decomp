#include "memcard.h"
int abs(int);
u16 AsciiToSjis(u8);
void DrawKanji(u16, u8 *);
int DrawSync(int);
void LoadImage(RECT *, void *);
void DrawSprite(int, int, int, int, int, int, int, int, int, int, int, int);
extern u8 *gTitleBuf;
extern short D_800DFF84, D_800DFF86;

/* draws a file title (up to 32 letters) with the console's own font; *mid gets the space nearest the middle */
int DrawCardTitle(u8 *s, int *mid) {
    RECT r;
    u8 *buf;
    int n, len;
    u16 ascii, c;
    short x, y;

    n = 0;
    len = 0;
    buf = gTitleBuf;
    *mid = -1;
    ascii = s[0] < 0x80 && s[1] < 0x80;
    while (*s != 0 && n < 32) {
        if (ascii)
            c = AsciiToSjis(s[0]);
        else
            c = (s[0] << 8) | s[1];
        if (c == 0x8140) {
            if (abs(16 - n) < abs(16 - *mid))
                *mid = n;
        } else {
            len = n + 1;
        }
        DrawKanji(c, buf);
        buf += 16;
        while (DrawSync(1) != 0) {
        }
        if (ascii)
            s++;
        else
            s += 2;
        n++;
        if (n == 16)
            buf = gTitleBuf + 0x1000;
    }
    buf = gTitleBuf;
    r.w = 0x80;
    r.h = 0x10;
    r.x = D_800DFF84;
    r.y = D_800DFF86;
    LoadImage(&r, buf);
    if (n > 16) {
        r.y += 16;
        LoadImage(&r, buf + 0x1000);
    }
    if (n != 0) {
        x = 0x100 - (n - 1) * 8;
        y = 0x1E;
        DrawSprite(x - 8, y - 8, 0, 0, n > 16 ? 0x100 : n * 16, 16, 0x80, 0x80, 0x80, 8, 0, 0x60);
        if (n > 16)
            DrawSprite(x + 0xF8, y - 8, 0, 16, (n - 16) * 16, 16, 0x80, 0x80, 0x80, 8, 0, 0x60);
    }
    return len;
}
