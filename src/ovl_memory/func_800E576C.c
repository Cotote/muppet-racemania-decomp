/* verify-rodata: 0x800E3F7C */
#include "memcard.h"
/* turns a double-width Shift-JIS title back into plain text (32 letters at most) and trims spaces off the end */
void SjisToText(u8 *s, u8 *d) {
    int left;

    left = 32;
    while (*s != 0 && left > 0) {
        *d = ' ';
        left--;
        switch (*s) {
        case 0x82:
            s++;
            switch (*s) {
            case 0x60 ... 0x79: /* A-Z */
                *d = *s + 0xE1;
                break;
            case 0x81 ... 0x9A: /* a-z, made capital */
                *d = *s + 0xC0;
                break;
            case 0x4F ... 0x58: /* 0-9 */
                *d = *s + 0xE1;
                break;
            }
            break;
        case 0x83 ... 0x8F:
            *d = ' ';
            s++;
            break;
        case 0x81:
            s++;
            switch (*s) {
            case 0x40:
                *d = ' ';
                break;
            case 0x46:
                *d = ':';
                break;
            case 0x8F:
                *d = '\\';
                break;
            case 0x44:
                *d = '.';
                break;
            case 0x68:
                *d = '"';
                break;
            case 0x43:
                *d = ',';
                break;
            case 0x48:
                *d = '?';
                break;
            case 0x49:
                *d = '!';
                break;
            case 0x65:
            case 0x66:
                *d = '\'';
                break;
            case 0x93:
                *d = '%';
                break;
            case 0x69:
                *d = '(';
                break;
            case 0x6A:
                *d = ')';
                break;
            case 0x6D:
            case 0x75:
                *d = '[';
                break;
            case 0x6E:
            case 0x76:
                *d = ']';
                break;
            case 0x81:
                *d = '=';
                break;
            case 0x71:
            case 0xE1:
                *d = '<';
                break;
            case 0x72:
            case 0xE2:
                *d = '>';
                break;
            case 0x96:
            case 0x9A:
                *d = '*';
                break;
            case 0x62:
                *d = '|';
                break;
            case 0x7B:
                *d = '+';
                break;
            case 0x7C:
                *d = '-';
                break;
            case 0x5E:
                *d = '/';
                break;
            case 0x47:
                *d = ';';
                break;
            }
            break;
        case 'a' ... 'z':
            *d = *s + 0xE0;
            break;
        default:
            *d = *s;
            break;
        }
        s++;
        d++;
    }
    left++;
    *d = 0;
    while (left < 32) {
        if (d[-1] != ' ')
            break;
        d[-1] = 0;
        d--;
        left++;
    }
}
