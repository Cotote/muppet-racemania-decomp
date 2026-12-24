#include "names.h"
typedef struct { short x, y, w, h; } RECT;
typedef struct { int f0; short x, y; int f8, fC; } TexInfo;
extern TexInfo gTextures[];
extern int MoveImage(RECT *, int, int);

/* ScrollTexture - copies texture rect `tex` (shifted by dx, dy) to the destination in up to four
 * MoveImage parts, wrapping at the split point (cw, ch) and scroll offset (sx, sy). */
void ScrollTexture(int tex, int dx, int dy, int w, int h, int cw, int ch, int sx, int sy) {
    RECT r;
    int x, y;
    int cx, rx, rw, rh, ty;
    x = gTextures[tex].x + dx / 4;
    y = gTextures[tex].y + dy;
    w /= 4;
    cw /= 4;
    cx = x + sx / 4;
    rx = cx + cw;
    rw = w - cw;
    rh = h - ch;
    ty = y + sy;
    r.x = rx;
    r.y = ty + ch;
    r.w = rw;
    r.h = rh;
    MoveImage(&r, x, y);
    if (ch > 0) {
        y += rh;
        r.x = rx;
        r.y = ty;
        r.w = rw;
        r.h = ch;
        MoveImage(&r, x, y);
    }
    y -= rh;
    if (cw > 0) {
        r.x = x + sx / 4;
        x += rw;
        r.y = y + sy + ch;
        r.w = cw;
        r.h = rh;
        MoveImage(&r, x, y);
        if (ch > 0) {
            r.y = y + sy;
            r.w = cw;
            r.h = ch;
            MoveImage(&r, x, y + rh);
        }
    }
}
