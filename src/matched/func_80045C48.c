#include "common.h"
/* UploadFadedPalette - uploads a 256-colour palette to VRAM at (x,y), converted from 24-bit RGB to 15-bit and
 * faded toward colour (r,g,b) by `fade`. Pure green (0,>=251,0) stays transparent (0); any other colour
 * that would become 0 is made 1; the top bit comes from D_800D89B0[i]. */
typedef struct { short x, y, w, h; } RECT;
extern u8 D_800D89B0[];
extern int SquareRoot0(int);
extern int LoadImage(RECT *, void *);
extern void DrawSync(int);

void UploadFadedPalette(int x, int y, int fade, short r, short g, short b, u8 *rgb) {
    struct { RECT r; u16 pal[256]; } s;
    int i;
    int c;
    int cr, cg, cb;

    if (fade < 0)
        fade = 0;
    fade = SquareRoot0(fade * (fade / 4 + 0xC0));
    if (fade != 0) {
        for (i = 0; i < 256; rgb += 3, i++) {
            if (rgb[0] == 0 && rgb[1] >= 0xFB && rgb[2] == 0) {
                c = 0;
            } else {
                cr = (r * fade + rgb[0] * (255 - fade) + 0x7F) / 2040;
                cg = (g * fade + rgb[1] * (255 - fade) + 0x7F) / 2040;
                cb = (b * fade + rgb[2] * (255 - fade) + 0x7F) / 2040;
                c = cr + (cg << 5) + (cb << 10);
                if (c == 0)
                    c = 1;
                c |= D_800D89B0[i] << 8;
            }
            s.pal[i] = c;
        }
    } else {
        for (i = 0; i < 256; rgb += 3, i++) {
            if (rgb[0] == 0 && rgb[1] >= 0xFB && rgb[2] == 0) {
                c = 0;
            } else {
                cr = rgb[0] >> 3;
                cg = rgb[1] >> 3;
                cb = rgb[2] >> 3;
                c = cr + (cg << 5) + (cb << 10);
                if (c == 0)
                    c = 1;
                c |= D_800D89B0[i] << 8;
            }
            s.pal[i] = c;
        }
    }
    s.r.w = 0x100;
    s.r.x = x;
    s.r.y = y;
    s.r.h = 1;
    LoadImage(&s.r, s.pal);
    DrawSync(0);
}
