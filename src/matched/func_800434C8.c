#include "names.h"
typedef struct {
    char pad0[0x4B7];
    unsigned char f4B7;
    char pad4B8[0x4EA - 0x4B8];
    signed char f4EA;
    signed char f4EB;
} Car;
extern int gCourse;

void SetRacerRumble(Car *car, short v) {
    if (gCourse != 30) {
        if (car->f4EA == 0 || car->f4EB == 0 || car->f4B7 * car->f4EA / car->f4EB < v) {
            car->f4B7 = v;
            car->f4EA = car->f4EB = v / 4;
        }
    }
}
