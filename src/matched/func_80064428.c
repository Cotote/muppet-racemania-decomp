#include "names.h"
extern int gTicks;

void EaseTo2(short *x, short *y, short tx, short ty, short div) {
    short n = gTicks;

    do {
        *x += (tx - *x) / div;
        *y += (ty - *y) / div;
    } while (--n > 0);
}
