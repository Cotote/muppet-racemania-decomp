#include "names.h"
/* DrawSkyImage - draws the scrolling sky backdrop: turns the camera's yaw change into a horizontal
 * scroll offset (wrapping at the sky image width), then copies the visible strip(s) of the sky image
 * to the screen at `pos` (a second copy when the strip wraps), honouring the vertical screen shake.
 * Sky info is an int array: [0] width, [1] height, [9] u, [10] v. */
typedef struct { short x, y, w, h; } RECT;
short D_800B0C9A;
int D_800B0684;
int D_800B0CDC;
int D_800B0BC4;
int D_800B0B40;
int D_800B0624;
RECT D_800B0D08;
extern int D_800ABBA8[];
extern int D_800ABBD4[];
extern short D_800B0F0A;
extern int D_800D4B8C[];
extern int D_800D4B90;
extern short D_801AF054;
extern int MoveImage(RECT *, int, int);

static inline void Strip(short *pos, int *s, int sw) {
    int w;
    int x;

    if (D_800B0D08.h + D_800D4B8C[0] > 0xF0)
        D_800B0D08.h = 0xF0 - D_800D4B8C[0];
    if (D_800B0D08.h >= 0) {
        w = sw;
        x = D_800B0B40;
        do {
            if (s[0] - x < w)
                D_800B0D08.w = s[0] - x;
            else
                D_800B0D08.w = w;
            D_800B0D08.x = s[9] + x;
            MoveImage(&D_800B0D08, pos[0] - (w - sw), pos[1] + D_800D4B8C[0]);
            w -= D_800B0D08.w;
            x = 0;
        } while (w > 0);
    }
}

void DrawSkyImage(short *pos) {
    int *s;
    int d;

    s = D_800ABBA8;
    if (D_800B0C9A != 0)
        s = D_800ABBD4;
    if (D_800B0684 == -1) {
        D_800B0BC4 = D_800B0CDC = -D_800B0F0A;
        D_800B0B40 = ((D_800B0BC4 * 0xE00 / 8192) & 0xFF) % s[0];
    } else {
        D_800B0CDC = -D_800B0F0A - D_800B0CDC;
        if (D_800B0CDC < -0x800)
            D_800B0CDC += 0x1000;
        else if (D_800B0CDC > 0x800)
            D_800B0CDC -= 0x1000;
        D_800B0BC4 += D_800B0CDC;
        D_800B0CDC = -D_800B0F0A;
        d = (D_800B0BC4 * 0xE00 / 8192) & 0xFF;
        d -= D_800B0684;
        if (d < -0x80)
            d += 0x100;
        else if (d > 0x80)
            d -= 0x100;
        D_800B0B40 = (D_800B0B40 + d) % s[0];
        while (D_800B0B40 < 0)
            D_800B0B40 = D_800B0B40 + s[0];
    }
    D_800B0684 = (D_800B0BC4 * 0xE00 / 8192) & 0xFF;
    d = 0;
    if (D_800D4B8C[0] < 0) {
        d = -D_800D4B8C[0];
        D_800D4B8C[0] = 0;
    }
    if (D_800B0624 != -0x8000)
        D_800B0B40 = D_800B0624;
    if (s[1] >= d && d >= 0 && D_800D4B90 > 0x800) {
        D_800B0D08.y = s[10] + d;
        D_800B0D08.h = s[1] - d;
        if (D_801AF054 == 320)
            Strip(pos, s, 320);
        else
            Strip(pos, s, 512);
    }
}
