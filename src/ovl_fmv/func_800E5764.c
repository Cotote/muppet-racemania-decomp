#include "fmv.h"
/* which power of two a size falls in */
short DLog2(int size) {
    short n;

    n = 0;
    while (size > 1) {
        size >>= 1;
        n++;
    }
    return n;
}
