/* verify-rodata: 0x800E3E0C */
#include "memcard.h"
/* turns plain text into double-width Shift-JIS, as card file titles need */
void TextToSjis(u8 *s, u16 *d) {
    int hi, lo;

    lo = 0;
    hi = 0;
    while (*s != 0) {
        switch (*s) {
        case 'a':
        case 'b':
        case 'c':
        case 'd':
        case 'e':
        case 'f':
        case 'g':
        case 'h':
        case 'i':
        case 'j':
        case 'k':
        case 'l':
        case 'm':
        case 'n':
        case 'o':
        case 'p':
        case 'q':
        case 'r':
        case 's':
        case 't':
        case 'u':
        case 'v':
        case 'w':
        case 'x':
        case 'y':
        case 'z':
            hi = 0x82;
            lo = *s + 0x20;
            break;
        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
        case 'A':
        case 'B':
        case 'C':
        case 'D':
        case 'E':
        case 'F':
        case 'G':
        case 'H':
        case 'I':
        case 'J':
        case 'K':
        case 'L':
        case 'M':
        case 'N':
        case 'O':
        case 'P':
        case 'Q':
        case 'R':
        case 'S':
        case 'T':
        case 'U':
        case 'V':
        case 'W':
        case 'X':
        case 'Y':
        case 'Z':
            hi = 0x82;
            lo = *s + 0x1F;
            break;
        case ' ':
            lo = 0x40;
            hi = 0x81;
            break;
        case ':':
            lo = 0x46;
            hi = 0x81;
            break;
        case '/':
            lo = 0x5E;
            hi = 0x81;
            break;
        }
        s++;
        *d++ = hi + (lo << 8);
    }
    *d = 0;
}
