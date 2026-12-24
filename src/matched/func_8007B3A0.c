#include "names.h"
typedef struct { char pad0[0x34]; int x, y, z; char pad40[0x30]; } View;
extern short gNumCameras;
extern View gCameras[];

int IsFarFromCameras(int x, int y, int z, int r) {
    short i;
    View *v = gCameras;
    unsigned int d = r * 2;

    for (i = 0; i < gNumCameras; i++, v++) {
        if ((unsigned int)(x - v->x + r) <= d && (unsigned int)(z - v->z + r) <= d &&
            (unsigned int)(y - v->y + r) <= d) {
            return 0;
        }
    }
    return 1;
}
