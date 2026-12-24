#include "memcard.h"
extern u16 *Krom2RawAdd(u16);

/* one 16 x 15 letter from the console's own font, with an outline */
void DrawKanji(u16 sjis, u8 *buf) {
    u16 *k, *r;
    u8 *p;
    int i, j;

    r = Krom2RawAdd(sjis);
    if (r != (u16 *)-1) {
        k = r;
        p = buf;
        for (i = 0; i < 16; i++) {
            for (j = 7; j >= 0; j--)
                *p++ = (*k >> j) & 1 ? 0 : 2;
            for (j = 15; j >= 8; j--)
                *p++ = (*k >> j) & 1 ? 0 : 2;
            k++;
            p += 0xF0;
        }
        p = buf + 1;
        for (i = 0; i < 15; i++) {
            for (j = 13; j >= 0; j--) {
                if (*p == 0) {
                    if (p[0x101] == 0)
                        p[0x101] = 1;
                    if (p[0x100] == 0)
                        p[0x100] = 1;
                    if (p[0xFF] == 0)
                        p[0xFF] = 1;
                    if (p[-1] == 0)
                        p[-1] = 1;
                    if (p[1] == 0)
                        p[1] = 1;
                }
                p++;
            }
            p += 0xF2;
        }
    }
}
