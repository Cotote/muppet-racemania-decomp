#include "memcard.h"
int CloseEvent(int);
void StopCARD(void);

/* closes the events and stops the card system */
void CloseCardEvents(void) {
    CloseEvent(gCard->swEvent[0]);
    CloseEvent(gCard->swEvent[1]);
    CloseEvent(gCard->swEvent[2]);
    CloseEvent(gCard->swEvent[3]);
    CloseEvent(gCard->hwEvent[0]);
    CloseEvent(gCard->hwEvent[1]);
    CloseEvent(gCard->hwEvent[2]);
    CloseEvent(gCard->hwEvent[3]);
    CloseEvent(gCard->swNew);
    StopCARD();
}
