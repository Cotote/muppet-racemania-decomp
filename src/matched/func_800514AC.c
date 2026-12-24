#include "names.h"
/* DrawRating - draws a 1-5 pip rating: picks which of 5 evenly spaced levels between lo and hi is
 * nearest to val, then draws that many icons centred on x (alternating shade).
 * Notes: builtin abs(); the short `bd` is reused for the icon row y + 0x19 (this is what makes reorg fill
 * the level loop's back-branch delay slot from the fall-through, like the original). */
extern void DrawSprite(int, int, int, int, int, int, int, int, int, int, int, int);

static inline void Pip(short x, short y, int shade) {
    DrawSprite(x - 12, y - 8, 0x40, 0, 0x18, 0x10, 0x80, shade, 0x80, 0x15, 0xB, 0x60);
}

int abs(int);
void DrawRating(short x, short y, short val, short lo, short hi) {
    short lv[5];
    short i, best, n;
    short d, bd;
    int v, r3;
    short px;
    lv[0] = lo;
    v = hi - lo;
    lv[1] = lo + v / 4;
    lv[2] = lo + v / 2;
    r3 = v * 3 / 4;
    best = 0;
    bd = abs(val - lo);
    lv[3] = lo + r3;
    lv[4] = hi;
    for (i = 1; i < 5; i++) {
        d = abs(val - lv[i]);
        if (d <= bd) {
            best = i;
            bd = d;
        }
    }
    n = best + 1;
    bd = y + 0x19;
    px = x - (n - 1) * 6;
    for (i = 0; i < n; i++) {
        Pip(px, bd, (i & 1) ? 0x40 : 0x80);
        px += 12;
    }
}
