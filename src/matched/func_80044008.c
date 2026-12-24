#include "common.h"
/* ShrinkImage - shrinks an image in place to a quarter (two halving passes), for 4-bit (bpp8 == 0,
 * packs two nibbles) or 8-bit pixels. */

void ShrinkImage(u8 *img, int w, int h, int bpp8) {
    u8 *dst, *src;
    int x, y;
    dst = img;
    src = dst;
    if (bpp8 == 0) {
        for (y = 0; y < h; y += 2) {
            for (x = 0; x < w; x += 4) {
                *dst++ = (src[0] & 0xF) + ((src[1] & 0xF) << 4);
                src += 2;
            }
            src += w / 2;
            dst += w / 4;
        }
    } else {
        for (y = 0; y < h; y += 2) {
            for (x = 0; x < w; x += 2) {
                *dst++ = *src;
                src += 2;
            }
            src += w;
            dst += w / 2;
        }
    }
    dst = img;
    src = dst;
    if (bpp8 == 0) {
        for (y = 0; y < h; y += 4) {
            for (x = 0; x < w; x += 8) {
                *dst++ = (src[0] & 0xF) + ((src[2] & 0xF) << 4);
                src += 4;
            }
            dst += (w * 2 + w) / 8;
            src += (w * 2 + w) / 2;
        }
    } else {
        for (y = 0; y < h; y += 4) {
            for (x = 0; x < w; x += 4) {
                *dst++ = *src;
                src += 4;
            }
            src += w * 3;
            dst += w * 3 / 4;
        }
    }
}
