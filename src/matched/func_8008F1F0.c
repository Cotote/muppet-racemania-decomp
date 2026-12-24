#include "names.h"
typedef struct { char pad0[0x13]; unsigned char id; } Char;
extern Char gCharacterInfo[];
typedef struct { int none; int bits[25][2]; } Groups;
extern Groups D_800E02BC;

void ResetVehicleUnlocks(void) {
    short i;
    unsigned char c;
    short id;

    D_800E02BC.none = 0xFF;
    for (i = 0; i < 25; i++) {
        D_800E02BC.bits[i][0] = 0;
        D_800E02BC.bits[i][1] = 0;
        c = gCharacterInfo[i].id;
        id = c;
        if (id != 0xFF) {
            D_800E02BC.bits[i][id / 32] |= 1 << (c & 0x1F);
        }
    }
}
