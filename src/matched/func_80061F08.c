#include "names.h"
extern signed char D_800B0C68;
extern signed char D_800B0DC6;
extern unsigned short *D_800D1C7C;
extern unsigned short *D_800D1C9C;

void CountWarps(void) {
    if (D_800D1C7C != 0 && (*D_800D1C7C & 3) == 0 && *D_800D1C7C >= 4) {
        D_800B0C68 = *D_800D1C7C / 2;
    } else {
        D_800B0C68 = 0;
    }
    if (D_800D1C9C != 0 && *D_800D1C9C % 3 == 0 && *D_800D1C9C >= 3) {
        D_800B0DC6 = *D_800D1C9C / 3;
    } else {
        D_800B0DC6 = 0;
    }
}
