#include "names.h"
typedef unsigned short u16;
extern u16 gPadHeld[];
extern u16 D_800B0DAA, gPadPrev, D_800B0BAE, D_800B0CE8, D_800B0CEA;
extern u16 ReadPad(int, int);
void ReadPads(void) {
    gPadPrev = gPadHeld[0];
    D_800B0BAE = D_800B0DAA;
    gPadHeld[0] = D_800B0CE8 = ReadPad(0, 1);
    D_800B0DAA = D_800B0CEA = ReadPad(1, 1);
}
