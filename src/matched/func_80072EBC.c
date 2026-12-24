/* verify-rodata: 0x800230DC */
#include "common.h"
/* GetMenuSize - works out how many columns/rows (D_800B07AA / D_800B07AB) the current menu screen has,
 * from the menu state flags, the screen number and the selected row. */
extern s8 D_800B07CB, D_800B07CC, D_800B07CD, D_800B07CE, gStatusChanged;
extern short D_800B0BD0, gMode, D_800B0E78, D_800B0E8A, D_800B0EA2, D_800B0F60;
extern int gCourse;
s8 D_800B07AA;
s8 D_800B07AB;

void GetMenuSize(void) {
    D_800B07AA = 1;
    D_800B07AB = 1;
    if (D_800B07CC != 0) {
        D_800B07AB = 2;
    } else if (D_800B07CB != 0) {
        D_800B07AB = 0x19;
        D_800B07AA = 0x19;
    } else if (D_800B07CE != 0) {
        D_800B07AB = 7;
    } else if (D_800B07CD != 0) {
        D_800B07AB = 2;
    } else if (gCourse == 0x1D) {
        if (D_800B0F60 == 1)
            D_800B07AB = 7;
    } else if (gCourse == 0x1E) {
        switch (gMode) {
        case 12:
            D_800B07AB = 7;
            break;
        case 13:
            D_800B07AB = 5;
            break;
        case 16:
            switch (D_800B0E8A) {
            case 6:
                D_800B07AB = 2;
                break;
            case 1:
                D_800B07AB = gStatusChanged ? 6 : 5;
                break;
            case 2:
                D_800B07AB = 4;
                break;
            case 3:
                D_800B07AB = 5;
                break;
            }
            break;
        }
    } else if (D_800B0BD0 != 0) {
        switch (D_800B0E78) {
        case 0:
        case 4:
        case 7:
            D_800B07AB = 4;
            break;
        case 1:
        case 5:
        case 8:
        case 10:
        case 11:
            D_800B07AB = 2;
            break;
        case 9:
            D_800B07AB = 3;
            break;
        }
    } else if (gMode == 0) {
        switch (D_800B0EA2) {
        case 0:
            D_800B07AB = gStatusChanged ? 6 : 5;
            break;
        case 1:
            D_800B07AB = 7;
            break;
        case 4:
            D_800B07AB = 3;
            break;
        case 5:
            D_800B07AB = 2;
            break;
        case 2:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
            D_800B07AB = 4;
            break;
        case 11:
            D_800B07AB = gStatusChanged ? 8 : 7;
            break;
        case 12:
            D_800B07AB = gStatusChanged ? 5 : 4;
            break;
        }
    }
    if (D_800B07AA <= 0)
        D_800B07AA = 1;
    if (D_800B07AB <= 0)
        D_800B07AB = 1;
}
