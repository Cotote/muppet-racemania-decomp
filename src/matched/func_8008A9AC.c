#include "names.h"
/* verify-rodata: 0x80023708 */
signed char D_800B0A61;
signed char D_800B0C7E;
extern signed char D_800B0C7F;
extern signed char D_800B0C80;
signed char D_800B0D2C;
extern signed char D_800B0D2D;
extern signed char D_800B0D2E;
extern int gCourse;

void SetBossCharacters(void) {
    D_800B0D2C = -1;
    D_800B0C7E = -1;
    D_800B0D2D = -1;
    D_800B0C7F = -1;
    D_800B0D2E = -1;
    D_800B0C80 = -1;
    D_800B0A61 = 0;
    switch (gCourse) {
    case 5:
        D_800B0C7E = 0x20;
        D_800B0D2C = 0x13;
        D_800B0A61 = 1;
        break;
    case 19:
        D_800B0C7E = 0x21;
        D_800B0D2C = 0x14;
        D_800B0A61 = 1;
        break;
    case 20:
        D_800B0C7E = 0x22;
        D_800B0D2C = 0x18;
        D_800B0C7F = 0x23;
        D_800B0D2D = 0x18;
        D_800B0C80 = 0x24;
        D_800B0D2E = 0x18;
        D_800B0A61 = 3;
        break;
    case 13:
        D_800B0C7E = 0x25;
        D_800B0D2C = 0x15;
        D_800B0C7F = 0x26;
        D_800B0D2D = 0x15;
        D_800B0A61 = 2;
        break;
    case 21:
        D_800B0C7E = 0x27;
        D_800B0D2C = 0x16;
        D_800B0A61 = 1;
        break;
    case 14:
        D_800B0C7E = 0x28;
        D_800B0D2C = 0x17;
        D_800B0A61 = 1;
        break;
    }
}
