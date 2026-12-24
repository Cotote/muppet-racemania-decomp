#include "fmv.h"

/* waits for a picture to be finished, but not for ever */
void StrSync(DECENV *dec, int mode) {
    volatile u32 tries;

    tries = 0x800000;
    while (dec->isdone == 0) {
        if (--tries == 0) {
            dec->isdone = 1;
            dec->rectid = dec->rectid ? 0 : 1;
            dec->slice.x = dec->rect[dec->rectid].x;
            dec->slice.y = dec->rect[dec->rectid].y;
        }
    }
    dec->isdone = 0;
}
