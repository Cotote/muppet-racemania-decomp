#include "names.h"
typedef struct {
    char pad0[0x47A];
    short wait;
    char pad47C[0x496 - 0x47C];
    unsigned short flags;
    char pad498[0x4D7 - 0x498];
    signed char f4D7;
    char pad4D8[0x504 - 0x4D8];
} Car;
extern unsigned short gEvent;
extern unsigned char *gRandomBytes;
extern short gMode;
extern short gNumRacers;

void InitAiModes(Car *cars, short n) {
    short i;
    int r;

    if (cars->flags & 2) {
        cars->flags ^= 2;
    }
    if (cars->flags & 4) {
        cars->flags ^= 4;
    }
    for (i = 0; i < n; i++, cars++) {
        cars->wait = 0;
        r = *gRandomBytes++ >> 6;
        if (r == 0 && (unsigned int)(gEvent - 2) < 2) {
            r = 1;
        }
        if (gMode == 7 && cars->f4D7 >= gNumRacers) {
            r = 2;
        }
        switch (r) {
        case 0:
            cars->flags |= 2;
            break;
        case 1:
            cars->flags |= 4;
            break;
        case 2:
        case 3:
            cars->wait = ((*gRandomBytes++ >> 3) + 29) * 60;
            break;
        }
    }
}
