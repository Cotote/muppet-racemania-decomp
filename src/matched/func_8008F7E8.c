#include "names.h"
extern signed char D_800C54B1[];
extern signed char gCheatCodes[][10];

short MatchCheatCode(void) {
    short i, j;

    for (i = 1; i < 7; i++) {
        for (j = 0; j < 10; j++) {
            if (D_800C54B1[-j] != gCheatCodes[i][j]) {
                goto next;
            }
        }
        return i;
    next:;
    }
    return -1;
}
