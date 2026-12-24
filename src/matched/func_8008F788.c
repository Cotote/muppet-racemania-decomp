#include "names.h"
extern signed char D_800B0810, D_800B080F, D_800B0811;
extern signed char gCheatInput[];
void ResetCheatInput(void) {
    short i;
    D_800B0810 = 1;
    D_800B080F = 0;
    D_800B0811 = -1;
    for (i = 0; i < 10; i++) {
        gCheatInput[i] = -1;
    }
}
