#include "names.h"
typedef struct { char pad[3]; unsigned char flags; } Slot;
int rand(void);
extern Slot gVehicleInfo[];
extern unsigned char D_800D1560[];

short RandomVehicle(short r) {
    int step = 683; /* 0x8000 / 48 */

again:
    r = rand() / step;
    if (!(gVehicleInfo[r].flags & 1) || D_800D1560[r] == 0xFF) {
        goto again;
    }
    return r;
}
