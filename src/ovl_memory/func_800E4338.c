#include "memcard.h"
extern u16 gSjisStart[3][2]; /* first Shift-JIS code and first ASCII code of 0-9, A-Z, a-z */
extern u16 gSjisPunct[];     /* punctuation */

/* Sony's sample code: one ASCII character to its double-width Shift-JIS code */
u16 AsciiToSjis(u8 c) {
    u16 sjis;
    u8 kind = 0;
    u8 punct = 0;

    if (c >= ' ' && c <= '/')
        punct = 1;
    else if (c >= '0' && c <= '9')
        kind = 0;
    else if (c >= ':' && c <= '@')
        punct = 11;
    else if (c >= 'A' && c <= 'Z')
        kind = 1;
    else if (c >= '[' && c <= '`')
        punct = 37;
    else if (c >= 'a' && c <= 'z')
        kind = 2;
    else if (c >= '{' && c <= '~')
        punct = 63;
    if (punct)
        sjis = gSjisPunct[c - ' ' - (punct - 1)];
    else
        sjis = gSjisStart[kind][0] + c - gSjisStart[kind][1];
    return sjis;
}
