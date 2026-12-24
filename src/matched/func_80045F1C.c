#include "common.h"
/* UploadSoftPalette - uploads a 256-colour palette (16 rows of 16) to VRAM at (x, y), each colour pulled
 * `amt`/256 of the way toward the average of the non-transparent colours of its row (desaturate/blur);
 * pure green stays transparent (0), black becomes 1, the top bit comes from D_800D89B0. */
typedef struct { short x, y, w, h; } RECT;
extern u8 D_800D89B0[];
extern int LoadImage(RECT *, void *);
extern void DrawSync(int);

void UploadSoftPalette(int x, int y, short amt, u8 *rgb) {
    struct { RECT r; u16 pal[256]; } s;
    short i, j, n;
    short ar, ag, ab;
    short k;
    int c;
    short cr, cg, cb;

    for (i = 0; i < 16; i++, rgb += 0x30) {
        ar = 0;
        ag = 0;
        ab = 0;
        n = 0;
        for (j = 0; j < 16; j++) {
            k = j * 3;
            if (rgb[k] == 0 && rgb[k + 1] >= 0xFB && rgb[k + 2] == 0)
                continue;
            n++;
            ar += rgb[k];
            ag += rgb[k + 1];
            ab += rgb[k + 2];
        }
        if (n != 0) {
            ar /= n;
            ag /= n;
            ab /= n;
        }
        for (j = 0; j < 16; j++) {
            k = j * 3;
            if (rgb[k] == 0 && rgb[k + 1] >= 0xFB && rgb[k + 2] == 0) {
                c = 0;
            } else {
                cr = rgb[k] + (ar - rgb[k]) * amt / 256;
                cg = rgb[k + 1] + (ag - rgb[k + 1]) * amt / 256;
                cb = rgb[k + 2] + (ab - rgb[k + 2]) * amt / 256;
                cr >>= 3;
                cg >>= 3;
                cb >>= 3;
                c = cr + (cg << 5) + (cb << 10);
                if (c == 0)
                    c = 1;
                c |= D_800D89B0[i * 16 + j] << 8;
            }
            s.pal[i * 16 + j] = c;
        }
    }
    s.r.w = 0x100;
    s.r.x = x;
    s.r.y = y;
    s.r.h = 1;
    LoadImage(&s.r, s.pal);
    DrawSync(0);
}
