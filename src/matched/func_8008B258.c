#include "names.h"
typedef struct { char pad0[0x4B2]; unsigned char ch; char pad4B3[0x504 - 0x4B3]; } Car;
typedef struct { char pad0[0x12]; unsigned char flags; char pad13[1]; } Char;
int rand(void);
extern Char gCharacterInfo[];
extern unsigned char D_800C3028[];
extern Car gRacers[];

short RandomFreeCharacter(short n) {
    int step = 683; /* 0x8000 / 48 */
    short r;
    short i;

again:
    r = rand() / step;
    for (i = 0; i < n; i++) {
        if (r == gRacers[i].ch) {
            goto again;
        }
    }
    if (D_800C3028[r] == 0xFF) {
        goto again;
    }
    if (!(gCharacterInfo[r].flags & 1)) {
        goto again;
    }
    return r;
}
