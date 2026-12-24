#include "names.h"
typedef struct { short angle; signed char f2; signed char f3; char pad[0x28]; } Spin;
signed char D_800B0E00;
extern Spin D_800D15C4[];
extern unsigned short *gLevelSections[]; /* table of level-section pointers (start address is a guess) */

void InitAmbientSounds(void) {
    short i, j;
    unsigned short v;

    D_800B0E00 = 0;
    if (gLevelSections[4] != 0) {
        v = *gLevelSections[4];
        if ((v & 0x1F) == 0) {
            D_800B0E00 = v >> 5;
            if (D_800B0E00 > 8) {
                D_800B0E00 = 8;
            }
            for (i = 0; i < D_800B0E00; i++) {
                for (j = 0; j < 3; j++) {
                    D_800D15C4[i * 3 + j].angle = j * 0x2AAB;
                    D_800D15C4[i * 3 + j].f2 = 0;
                    D_800D15C4[i * 3 + j].f3 = -1;
                }
            }
        }
    }
}
