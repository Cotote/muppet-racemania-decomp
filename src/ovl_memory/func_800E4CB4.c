#include "memcard.h"
extern int TestEvent(int);
extern int gCardState;
extern short gCardChanged;
extern int _card_info(int);

/* asks the card in PORT for its state and waits: 0 = fine, 1 = error, 2 = no card, 3 = new card */
int GetCardState(int port) {
    if (port == 0)
        _card_info(0);
    else
        _card_info(0x10);
    gCardState = -1;
    do {
        if (TestEvent(gCard->swEvent[0]) == 1) {
            gCardState = 0;
            gCardChanged = 0;
        } else if (TestEvent(gCard->swEvent[1]) == 1) {
            gCardState = 1;
            gCardChanged = 0;
        } else if (TestEvent(gCard->swEvent[2]) == 1) {
            gCardState = 2;
            gCardChanged = 1;
        } else if (TestEvent(gCard->swEvent[3]) == 1) {
            if (gCardChanged)
                gCardState = 3;
            else
                gCardState = 0;
        }
    } while (gCardState == -1);
    return gCardState;
}
