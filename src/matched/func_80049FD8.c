#include "common.h"
/* DrawDamageGauge - draws a racer's damage/boost gauge at (x, y): big (mode != 0) or small, filled from the
 * bottom by f43E (0..1000), flashing random colours between 801 and 999; at 1000+ the small one shows a
 * text label instead. */
typedef struct { u8 pad[0x43E]; u16 f43E; } Racer;
extern u8 *gRandomBytes;
extern char D_800B06AC[];
extern void DrawSprite(int, int, int, int, int, int, int, int, int, int, int, int);
extern void DrawText(char *, int, int, int, int, int, int);

static inline int Top(int y, int h, int half) {
    return y - (h - half);
}

void DrawDamageGauge(short x, short y, Racer *p, short big) {
    u8 r, g, b;
    short h;
    int v = p->f43E;
    short t = v;

    if (p->f43E >= 801 && p->f43E < 1000) {
        r = *gRandomBytes++;
        g = *gRandomBytes++;
        b = *gRandomBytes++;
    } else {
        r = g = b = 0x80;
    }
    if (big) {
        h = 20 - t / 50;
        if (h > 0)
            DrawSprite(x - 13, Top(y, h, 10), 0xE2, 0x40 - h, 0x1A, h, 0x80, 0x80, 0x80, 0x15, 3, 0x60);
        DrawSprite(x - 13, y - 10, 0xE2, 0x2C, 0x1A, 20, r, g, b, 0x15, 3, 0);
        DrawSprite(x - 17, y - 12, 0xC0, 0x28, 0x22, 0x18, 0x80, 0x80, 0x80, 0x15, 3, 0x60);
    } else {
        if (t >= 1000) {
            DrawText(D_800B06AC, x, y, 0, 0, 5, 0x60);
            return;
        }
        h = 16 - t * 16 / 1000;
        if (h > 0)
            DrawSprite(x - 9, Top(y, h, 8), 0xE8, 0x23 - h, 0x12, h, 0x80, 0x80, 0x80, 0x15, 3, 0x60);
        DrawSprite(x - 9, y - 8, 0xE8, 0x13, 0x12, 16, r, g, b, 0x15, 3, 0);
        DrawSprite(x - 12, y - 10, 0xE8, 0, 0x18, 0x13, 0x80, 0x80, 0x80, 0x15, 3, 0x60);
    }
}
