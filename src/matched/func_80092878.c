#include "names.h"
extern signed char gCharacterGrid[5][5];
typedef struct { char pad0[0x13]; unsigned char id; } Char;
extern Char gCharacterInfo[];

short FindCharacterSlot(short id) {
    short i, j;

    for (j = 0; j < 5; j++) {
        for (i = 0; i < 5; i++) {
            if (gCharacterInfo[gCharacterGrid[j][i]].id == id) {
                return i + j * 5;
            }
        }
    }
    return -1;
}
