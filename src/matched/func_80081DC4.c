#include "names.h"
/* ReturnZero - a stub that ignores its pointer and always returns 0. The original keeps an unused 16-byte local, which
 * is all its stack frame holds. */
int ReturnZero(void *p) {
    int unused[4];
    return 0;
}
