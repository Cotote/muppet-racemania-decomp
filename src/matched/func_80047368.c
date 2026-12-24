#include "names.h"
/* verify-rodata: 0x80022754 */
/* strips an accent from a (code page 437 style) letter: *c becomes the plain letter, *accent its accent */
void SplitAccent(unsigned char *c, short *accent) {
    *accent = -1;
    switch (*c) {
    case 0x81:
    case 0x9A:
        *c = 0x55;
        *accent = 3;
        break;
    case 0x84:
    case 0x8E:
        *c = 0x41;
        *accent = 3;
        break;
    case 0x89:
    case 0xD3:
        *c = 0x45;
        *accent = 3;
        break;
    case 0x8B:
    case 0xD8:
        *c = 0x49;
        *accent = 3;
        break;
    case 0x94:
    case 0x99:
        *c = 0x4F;
        *accent = 3;
        break;
    case 0xA4:
    case 0xA5:
        *c = 0x4E;
        *accent = 4;
        break;
    case 0xC6:
    case 0xC7:
        *c = 0x41;
        *accent = 4;
        break;
    case 0xE4:
    case 0xE5:
        *c = 0x4F;
        *accent = 4;
        break;
    case 0x83:
    case 0xB6:
        *c = 0x41;
        *accent = 0;
        break;
    case 0x88:
    case 0xD2:
        *c = 0x45;
        *accent = 0;
        break;
    case 0x8C:
    case 0xD7:
        *c = 0x49;
        *accent = 0;
        break;
    case 0x93:
    case 0xE2:
        *c = 0x4F;
        *accent = 0;
        break;
    case 0x96:
    case 0xEA:
        *c = 0x55;
        *accent = 0;
        break;
    case 0x82:
    case 0x90:
        *c = 0x45;
        *accent = 1;
        break;
    case 0xA0:
    case 0xB5:
        *c = 0x41;
        *accent = 1;
        break;
    case 0xA2:
    case 0xE0:
        *c = 0x4F;
        *accent = 1;
        break;
    case 0xA3:
    case 0xE9:
        *c = 0x55;
        *accent = 1;
        break;
    case 0xA1:
    case 0xD6:
        *c = 0x49;
        *accent = 1;
        break;
    case 0xEC:
    case 0xED:
        *c = 0x59;
        *accent = 1;
        break;
    case 0x85:
    case 0xB7:
        *c = 0x41;
        *accent = 2;
        break;
    case 0x8A:
    case 0xD4:
        *c = 0x45;
        *accent = 2;
        break;
    case 0x8D:
    case 0xDE:
        *c = 0x49;
        *accent = 2;
        break;
    case 0x95:
    case 0xE3:
        *c = 0x4F;
        *accent = 2;
        break;
    case 0x97:
    case 0xEB:
        *c = 0x55;
        *accent = 2;
        break;
    }
}
