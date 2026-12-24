#include "memcard.h"
int TestEvent(int);

/* clears old software events */
void ClearSwEvents(void) {
    TestEvent(gCard->swEvent[0]);
    TestEvent(gCard->swEvent[1]);
    TestEvent(gCard->swEvent[2]);
    TestEvent(gCard->swEvent[3]);
}
