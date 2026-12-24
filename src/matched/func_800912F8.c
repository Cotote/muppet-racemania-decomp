#include "names.h"
typedef struct {
    char pad0[0x4C7];
    unsigned char demo;
    char pad4C8[0x4DF - 0x4C8];
    signed char f4DF;
} Car;
short AiDrive(Car *);
short AiFollowPath(Car *, int);
extern unsigned short gModeFlags;
extern short gEvent;
extern unsigned char *gRandomBytes;

short GetAiPad(Car *car) {
    unsigned int pad;

    if (gEvent == 3) {
        pad = 0;
        if (car->demo != 0) {
            pad = *gRandomBytes++ < 16 ? -0x8000 : 0;
            if (*gRandomBytes++ == 0) {
                car->f4DF = (car->f4DF + 1) & 1;
            }
            if (car->f4DF < 2) {
                pad |= 0x80;
            } else {
                pad |= 0x20;
            }
        }
        return pad & 0x80A0;
    }
    if (gEvent == 2 || (gModeFlags & 1)) {
        return AiDrive(car);
    }
    return AiFollowPath(car, car->f4DF);
}
