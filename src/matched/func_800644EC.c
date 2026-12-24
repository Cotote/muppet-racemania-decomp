#include "names.h"
extern int gTicks;

void EaseTo3(short *x, short *y, short *z, short tx, short ty, short tz, short div) {
    short n = gTicks;

    do {
        *x += (tx - *x) / div;
        *y += (ty - *y) / div;
        *z += (tz - *z) / div;
    } while (--n > 0);
}
